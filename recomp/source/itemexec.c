#include "gstate.h"
/* Item-definition callback execution recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); the actor the item acts at. */
struct item_actor {
    struct item_actor far *next;          /* +0x00 chain link */
    struct item_actor far *previous;      /* +0x04 backward link */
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
    unsigned char state_flags;            /* +0x2d state bits; 0x80 = no longer there */
};

/* Pool-record header view (catalog 1); the item being executed. */
struct executable_item {
    struct executable_item far *next;     /* +0x00 chain link */
    struct executable_item far *previous; /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low bits index the variant table */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
struct item_definition {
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
struct item_map_cell {
    unsigned int record_group;            /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned int actor_group;             /* +0x02 indexes the creature list table at 0x40ACE */
    unsigned int blocker_group;           /* +0x04 indexes the record list table at 0x40AD2 */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct item_map_cell item_map_row[50];

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct item_display_cell {
    unsigned char glyph;
    unsigned char flags;                  /* bit 1 marks the square changed */
};

typedef struct item_display_cell item_display_row[50];

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct item_shared_state {
    char before_output_glyph[0x60];       /* leading state words — unread here */
    unsigned char output_glyph;           /* +0x60 the one-character string glyphs are drawn through */
    char before_cells[0xa7];              /* messages, view metrics, tables — unread here */
    item_map_row far *cells;              /* +0x108 the grid pointer */
    char before_wipe[4];                  /* +0x10c unread here */
    void far *wipe_image;                 /* +0x110 the blank-square image */
    int view_row;                         /* +0x114 top map row the view shows */
    int view_column;                      /* +0x116 left map column the view shows */
    char before_display[0x23];            /* clock, level, view corners, queues — unread here */
    item_display_row far *display;        /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct item_actor far *hero;          /* +0x143 the hero pointer */
};

/* Display setup block view (base 0x51940; catalog 12). */
struct item_screen_state {
    char before_row_scale[0x98b];         /* driver and layout state — unread here */
    unsigned int row_scale;               /* +0x98b square pixel step across (0x522CB) */
    char before_ring_colour[0x0c];        /* unread here */
    int ring_colour;                      /* +0x999 colour effect glyphs are drawn in (0x522D9) */
    char before_column_scale[8];          /* unread here */
    unsigned int column_scale;            /* +0x9a3 square pixel step down (0x522E3) */
};

typedef int (far *item_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define item_definitions ((struct item_definition near *)QMAJIK_TYPE_BYTES)
#define item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct item_definition item_definitions[177];
item_handler item_handlers[1];
#endif

extern unsigned char actor_detach_error;
extern unsigned char display_mode;
#define item_shared \
    (*(struct item_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define item_screen                                                \
    (*(struct item_screen_state far *)                              \
         ((unsigned char far *)&display_mode - 2417U))
#define item_cell_groups \
    (*(void far * far * near *)&actor_detach_error)
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();

/* Run an item's handlers at the actor's own square: draw the
   definition's glyph when the square is in the hero's view and sight,
   then run the on-creature handler on the actor itself, the on-lying
   handler on the square's floor chain, and the always handler.  An
   actor no longer there (state bit 0x80) is skipped. */
int execute_item_callbacks(struct item_actor far *actor,
                           struct executable_item far *item)
{
    unsigned char glyph;
    void far *lying_record;
    int result;
    unsigned int definition;
    register int row;
    register int column;

    if ((actor->state_flags & 0x80) != 0)
        return 0;

    row = actor->row;
    column = actor->column;
    glyph = item_definitions[item->definition & 0x7fff].glyph;
    definition = item->definition & 0x7fff;
    result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        path_reaches_coordinate(item_shared.hero, row, column) != 0) {
        moveto(
            (row - item_shared.view_row + 1) * item_screen.row_scale,
            (column - item_shared.view_column + 1) *
                item_screen.column_scale);
        item_shared.output_glyph = glyph;
        draw_game_text(item_screen.ring_colour,
                       &item_shared.output_glyph);
        item_shared.display[row][column].glyph = item_shared.output_glyph;
        item_shared.display[row][column].flags |= 1;
    }

    if (item_definitions[definition].on_creature_handler != 0)
        result = item_handlers[
            item_definitions[definition].on_creature_handler](actor, item);

    if (item_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = item_cell_groups[
                 item_shared.cells[row][column].record_group]) != 0)
            result = item_handlers[
                item_definitions[definition].on_lying_handler](lying_record,
                                                               item);
    }

    if (item_definitions[definition].always_handler != 0)
        result = item_handlers[
            item_definitions[definition].always_handler](item, row,
                                                         column);
    return result;
}
