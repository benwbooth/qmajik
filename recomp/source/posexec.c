#include "gstate.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#ifndef QMAJIK_POSEXEC_COMMON
#define QMAJIK_POSEXEC_COMMON

/* Item-record view (catalog 6); an effect record lying on a square. */
struct position_record {
    struct position_record far *next;     /* +0x00 chain link */
    struct position_record far *previous; /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b copied from the descriptor */
    unsigned char grade;                  /* +0x0c copied from the descriptor */
    unsigned char row;                    /* +0x0d the square it lies on */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f variant within the kind's table */
    unsigned int flags;                   /* +0x10 item flags; 0x80 marks a freed record */
};

/* Pool-record header view (catalog 1); the action being executed. */
struct position_action {
    struct position_action far *next;     /* +0x00 chain link */
    struct position_action far *previous; /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low bits index the variant table */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
struct position_action_definition {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales a record's magnitude down */
    unsigned char glyph;                  /* +0x04 glyph drawn while the effect travels */
    char far *name;                       /* +0x05 the variant's display name */
    unsigned int flags;                   /* +0x09 flag word */
    unsigned int strength;                /* +0x0b master strength word */
    int handler;                          /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                 /* +0x0f handler run on what lies at the square */
    int on_creature_handler;              /* +0x11 handler run on the creature at the square */
    int always_handler;                   /* +0x13 handler always run for the square */
    int effect_kind;                      /* +0x15 kind of the per-square record a spread updates */
    unsigned int clear_mask;              /* +0x17 expiry clear mask */
    char before_gone_text[2];             /* +0x19 no reader recovered */
    char far *gone_text;                  /* +0x1b expiry message */
    char entry_tail[2];                   /* +0x1f no reader recovered */
};

/* Eight-byte grid entry (catalog 9). */
struct position_map_cell {
    unsigned int object_group;            /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned int actor_group;             /* +0x02 indexes the creature list table at 0x40ACE */
    unsigned int record_group;            /* +0x04 indexes the record list table at 0x40AD2 */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct position_map_cell position_map_row[50];

/* Screen/terrain grid cell: glyph plus attribute bits; bit 1 marks the
   square changed, bit 2 is the scratch mark the area passes consume. */
struct position_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct position_display_cell position_display_row[50];

/* Opaque creature record; only its address is used here. */
struct position_focus_actor {
    int opaque;
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct position_shared_state {
    char before_output_glyph[0x60];       /* leading state words — unread here */
    unsigned char output_glyph;           /* +0x60 the one-character string glyphs are drawn through */
    char before_map[0xa7];                /* messages, view metrics, tables — unread here */
    position_map_row far *map;            /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_display[0x23];            /* clock, level, view corners, queues — unread here */
    position_display_row far *display;    /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct position_focus_actor far *hero;/* +0x143 the hero pointer */
};

/* Display setup block view (base 0x51940; catalog 12). */
struct position_screen_state {
    char before_row_scale[0x98b];         /* driver and layout state — unread here */
    unsigned int row_scale;               /* +0x98b square pixel step across (0x522CB) */
    char before_ring_colour[0x0c];        /* unread here */
    int ring_colour;                      /* +0x999 colour effect glyphs are drawn in (0x522D9) */
    char before_column_scale[8];          /* unread here */
    unsigned int column_scale;            /* +0x9a3 square pixel step down (0x522E3) */
};

typedef int (far *position_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define position_action_definitions \
    ((struct position_action_definition near *)QMAJIK_TYPE_BYTES)
#define position_handlers ((position_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct position_action_definition position_action_definitions[177];
position_handler position_handlers[1];
#endif

extern unsigned char actor_detach_error;
extern unsigned char display_mode;
#define position_shared \
    (*(struct position_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define position_screen                                            \
    (*(struct position_screen_state far *)                          \
         ((unsigned char far *)&display_mode - 2417U))
#define position_object_groups \
    (*(void far * far * near *)&actor_detach_error)
#define position_actor_groups \
    (*(void far * far * near *)(&actor_detach_error + 4U))
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Run an action's handlers at a positioned record's own square: draw
   the definition's glyph when the square is in the hero's view and
   sight, then run the on-creature, on-lying, and always handlers.
   A freed record (flags 0x80) is skipped.  The position parameter is
   reused to hold the lying record, as in the original. */
int execute_position_callbacks(struct position_record far *position,
                               struct position_action far *action)
{
    unsigned char glyph;
    void far *creature_record;
    int result;
    register unsigned definition;
    register int row;
    int column;

    if (position->flags == 0x80)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->definition & 0x7fff].glyph;
    definition = action->definition & 0x7fff;
    result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        path_reaches_coordinate(position_shared.hero,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_row + 1) *
                position_screen.row_scale,
            (position->column - position_shared.view_column + 1) *
                position_screen.column_scale);
        position_shared.output_glyph = glyph;
        draw_game_text(0, &position_shared.output_glyph);
        position_shared.display[position->row][position->column].glyph =
            position_shared.output_glyph;
        position_shared.display[position->row][position->column].flags |= 1;
    }

    if (position_action_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = position_actor_groups[
                 position_shared.map[row][column].actor_group]) != 0)
            result = position_handlers[
                position_action_definitions[definition].on_creature_handler](
                    creature_record, action);
    }

    if (position_action_definitions[definition].on_lying_handler != 0) {
        if ((position = position_object_groups[
                 position_shared.map[row][column].object_group]) != 0)
            result = position_handlers[
                position_action_definitions[definition].on_lying_handler](
                    position, action);
    }

    if (position_action_definitions[definition].always_handler != 0)
        result = position_handlers[
            position_action_definitions[definition].always_handler](
                action, row, column);
    return result;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Run an action's handlers at one marked map square (bit 2 of the
   screen-grid attribute): draw the definition's glyph when the square
   is in the hero's view and sight, run the on-creature, on-lying, and
   always handlers, then clear the mark. */
int execute_cell_position_callbacks(register int row, register int column,
                                    struct position_action far *action)
{
    unsigned char glyph;
    void far *creature_record;
    void far *lying_record;
    int result;

    glyph = position_action_definitions[
        action->definition & 0x7fff].glyph;
    if ((position_shared.display[row][column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            path_reaches_coordinate(position_shared.hero,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_row + 1) *
                    position_screen.row_scale,
                (column - position_shared.view_column + 1) *
                    position_screen.column_scale);
            position_shared.output_glyph = glyph;
            draw_game_text(position_screen.ring_colour,
                           &position_shared.output_glyph);
            position_shared.display[row][column].glyph =
                position_shared.output_glyph;
            position_shared.display[row][column].flags |= 1;
        }

        if (position_action_definitions[
                action->definition & 0x7fff].on_creature_handler != 0) {
            if ((creature_record = position_actor_groups[
                     position_shared.map[row][column].actor_group]) != 0)
                result = position_handlers[position_action_definitions[
                    action->definition & 0x7fff].on_creature_handler](
                        creature_record, action);
        }

        if (position_action_definitions[
                action->definition & 0x7fff].on_lying_handler != 0) {
            if ((lying_record = position_object_groups[
                     position_shared.map[row][column].object_group]) != 0)
                result = position_handlers[position_action_definitions[
                    action->definition & 0x7fff].on_lying_handler](
                        lying_record, action);
        }

        if (position_action_definitions[
                action->definition & 0x7fff].always_handler != 0)
            result = position_handlers[position_action_definitions[
                action->definition & 0x7fff].always_handler](
                    action, row, column);

        position_shared.display[row][column].flags &= 0xfd;
    }
    return result;
}
#endif
