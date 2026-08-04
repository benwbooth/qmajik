#include "gstate.h"
/* Grid-line effect tracing and callback dispatch recovered from MAJIK.EXE. */

extern int __abs__(int value);

/* Pool-record header view (catalog 1); the effect being traced. */
struct trace_source {
    struct trace_source far *next;        /* +0x00 chain link */
    struct trace_source far *previous;    /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low bits index the variant table */
};

/* Declared but never used in the recovered code. */
struct trace_entity {
    char opaque[4];
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
struct trace_definition {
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
struct trace_map_cell {
    unsigned int object_index;            /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned int actor_index;             /* +0x02 indexes the creature list table at 0x40ACE */
    unsigned int record_index;            /* +0x04 indexes the record list table at 0x40AD2 */
    int terrain;                          /* +0x06 the position's kind word (3/8 block the trace) */
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct trace_display_cell {
    unsigned char glyph;
    unsigned char flags;                  /* bit 1 marks the square changed */
};

typedef struct trace_map_cell trace_map_row[50];
typedef struct trace_display_cell trace_display_row[50];
typedef int (far *trace_handler)();

/* Creature-record view (catalog 3); only the square is read here. */
struct trace_actor {
    struct trace_actor far *next;         /* +0x00 chain link */
    struct trace_actor far *previous;     /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct trace_shared_state {
    char before_output_glyph[0x60];       /* leading state words — unread here */
    unsigned char output_glyph;           /* +0x60 the one-character string glyphs are drawn through */
    char before_map[0xa7];                /* messages, view metrics, tables — unread here */
    trace_map_row far *map;               /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_display[0x23];            /* clock, level, view corners, queues — unread here */
    trace_display_row far *display_map;   /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct trace_actor far *hero;         /* +0x143 the hero pointer */
};

/* Display setup block view (base 0x51940; catalog 12). */
struct trace_graphics_state {
    char before_cell_width[0x98b];        /* driver and layout state — unread here */
    int cell_width;                       /* +0x98b square pixel step across (0x522CB) */
    char before_ring_colour[0x0c];        /* unread here */
    int ring_colour;                      /* +0x999 colour traced glyphs are drawn in (0x522D9) */
    char before_cell_height[8];           /* unread here */
    int cell_height;                      /* +0x9a3 square pixel step down (0x522E3) */
};

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define trace_definitions ((struct trace_definition near *)QMAJIK_TYPE_BYTES)
#define trace_handlers ((trace_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct trace_definition trace_definitions[1];
trace_handler trace_handlers[1];
#endif
extern struct trace_shared_state far trace_shared;
extern struct trace_graphics_state far trace_graphics;
extern unsigned long far * far trace_object_table;
extern unsigned long far * far trace_actor_table;

extern unsigned char actor_detach_error;
extern unsigned char display_mode;
#define trace_shared \
    (*(struct trace_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define trace_graphics                                             \
    (*(struct trace_graphics_state far *)                           \
         ((unsigned char far *)&display_mode - 2417U))
#define trace_object_table \
    (*(unsigned long far * near *)&actor_detach_error)
#define trace_actor_table \
    (*(unsigned long far * near *)(&actor_detach_error + 4U))

extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();

/* Trace the effect line from *row/*column toward the target square:
   at every square reached, draw the glyph when the square is in view
   and the hero's sight path reaches it, then run the definition's
   on-creature, on-lying, and always handlers.  Blocking terrain (kind
   3 or 8) ends the trace unless ignore_terrain is set; each square
   costs 10 of remaining_range.  Returns the last handler result. */
int trace_grid_effect(struct trace_source far *source,
                      int far *row, int far *column,
                      int target_row, int target_column,
                      int remaining_range, int glyph,
                      int ignore_terrain)
{
    int row_difference;
    int column_difference;
    int row_step;
    int column_step;
    int terrain;
    int result;
    unsigned int definition;
    int intercept;
    int direction;
    unsigned long lying_record;
    unsigned long creature_record;
    register int row_magnitude;
    register int column_magnitude;

    definition = source->definition & 0x7fff;
    row_difference = target_row - *row;
    column_difference = target_column - *column;
    row_magnitude = __abs__(row_difference);
    column_magnitude = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    result = 0;
    intercept = (*row * column_difference * -1) +
                (*column * row_difference);

    /* Line shapes: 1 diagonal, 2 vertical, 4 horizontal,
       8 mostly-vertical, 0x10 mostly-horizontal. */
    if (row_magnitude == column_magnitude)
        direction = 1;
    if (column_magnitude > row_magnitude)
        direction = 8;
    if (row_magnitude > column_magnitude)
        direction = 0x10;
    if (row_magnitude == 0)
        direction = 2;
    if (column_magnitude == 0)
        direction = 4;

    row_magnitude = row_difference;
    column_magnitude = column_difference;
    while (row_difference != 0 || column_difference != 0) {
        switch (direction) {
        case 1:
            *row += row_step;
        case 2:
            *column += column_step;
            break;
        case 4:
            *row += row_step;
            break;
        case 8:
            *column += column_step;
            *row = (intercept - (*column * row_magnitude)) /
                   (column_magnitude * -1);
            break;
        case 0x10:
            *row += row_step;
            *column = ((*row * column_magnitude) + intercept) / row_magnitude;
            break;
        }

        if (position_is_in_view(*row, *column) == 0)
            goto trace_callbacks;
        if (path_reaches_coordinate(trace_shared.hero,
                                    *row, *column) == 0)
            goto trace_callbacks;

        if (glyph != 0) {
            moveto(
                (*row - trace_shared.view_row + 1) *
                    trace_graphics.cell_width,
                (*column - trace_shared.view_column + 1) *
                    trace_graphics.cell_height);
            trace_shared.output_glyph = (char)glyph;
            draw_game_text(trace_graphics.ring_colour,
                           &trace_shared.output_glyph);
            trace_shared.display_map[*row][*column].glyph = (char)glyph;
            trace_shared.display_map[*row][*column].flags |= 1;
        }

trace_callbacks:
        if (trace_definitions[definition].on_creature_handler != 0) {
            if ((creature_record = trace_actor_table[
                     trace_shared.map[*row][*column].actor_index]) != 0)
                result = trace_handlers[
                    trace_definitions[definition].on_creature_handler](
                        creature_record, source);
        }

        if (trace_definitions[definition].on_lying_handler != 0) {
            if ((lying_record = trace_object_table[
                     trace_shared.map[*row][*column].object_index]) != 0)
                result = trace_handlers[
                    trace_definitions[definition].on_lying_handler](
                        lying_record, source);
        }

        if (trace_definitions[definition].always_handler != 0)
            result = trace_handlers[
                trace_definitions[definition].always_handler](source,
                                                              *row,
                                                              *column);

        if (ignore_terrain == 0) {
            terrain = trace_shared.map[*row][*column].terrain;
            if (terrain == 3 || terrain == 8)
                break;
        }

        if ((remaining_range -= 10) <= 0)
            break;
        row_difference = target_row - *row;
        column_difference = target_column - *column;
    }
    return result;
}
