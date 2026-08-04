#include "gstate.h"
/* Creature-glyph refresh for one map square recovered from MAJIK.EXE. */

/* One 8-byte grid entry (recomp/NAMING-catalog.md section 9). */
struct map_cell {
    int floor_list;                     /* +0x00: slot in the floor-list table (0x40ACA) */
    int creature_slot;                  /* +0x02: slot in the creature-list table (0x40ACE) */
    int record_list;                    /* +0x04: slot in the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: the square's kind word */
};

/* One screen cell: glyph plus change/seen flag bits. */
struct display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1: changed, redraw pass picks it up */
};

/* Partial creature-record view down to the glyph byte at +0x2e. */
struct creature_record {
    struct creature_record far *next;   /* +0x00 */
    struct creature_record far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e: its display code */
};

typedef struct map_cell map_row[50];
typedef struct display_cell display_row[50];

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * grid, the view corner and the screen grid are read here.
 */
struct shared_map_state_record {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char undecoded_b[0x0b];    /* +0x61: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    map_row far *grid;                  /* +0x108: the 100x50 grid of 8-byte squares */
    unsigned char undecoded_d[4];       /* +0x10c: not yet decoded */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char undecoded_e[6];       /* +0x118: not yet decoded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char undecoded_f[7];       /* +0x122: not yet decoded */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char undecoded_g[4];       /* +0x12d: not yet decoded */
    void far *holders;                  /* +0x131: event queue / holder list head */
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    display_row far *display;           /* +0x13b: the screen cell grid */
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
/* &actor_detach_error anchors the list-table region: 4 bytes past the
   floor-list pointer (0x40ACA) sits the pointer to the creature-list
   table (0x40ACE), whose slots hold the creatures standing on squares. */
#define creature_lists \
    (*(struct creature_record far * far * far *) \
      (&actor_detach_error + 4U))
extern int position_is_in_view();
extern int moveto();
extern int draw_game_text();
extern unsigned char display_mode;
/* The square's pixel steps across (0x522CB) and down (0x522E3). */
#define tile_step_across \
    (*(int far *)(&display_mode + 26U))
#define tile_step_down \
    (*(int far *)(&display_mode + 50U))

/* Draw the creature standing on a square: look its record up through the
   grid entry's creature slot; when its glyph (+0x2e) differs from the
   screen cell, rewrite the cell -- drawn in place when on view, otherwise
   only marked changed. */
int update_map_display_cell(int unused_actor, int unused_record, int row, int column)
{
    struct creature_record far *creature;
    register int square_row;
    register int square_column;

    square_column = column;
    square_row = row;
    creature = creature_lists[
        shared_map_state.grid[square_row][square_column].creature_slot];
    if (creature != 0) {
        if (shared_map_state.display[square_row][square_column].glyph !=
            creature->glyph) {
            shared_map_state.display[square_row][square_column].glyph =
                creature->glyph;
            if (position_is_in_view(square_row, square_column)) {
                /* rows step across the screen, columns step down */
                moveto(
                    (square_row - shared_map_state.view_top + 1) *
                        tile_step_across,
                    (square_column - shared_map_state.view_left + 1) *
                        tile_step_down);
                shared_map_state.output_glyph =
                    shared_map_state.display[square_row][square_column].glyph;
                draw_game_text(0, &shared_map_state.output_glyph);
            } else {
                shared_map_state.display[square_row][square_column].flags |= 1;
            }
        }
    }
    return 0;
}
