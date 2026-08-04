#include "gstate.h"
/* Expanding random map-object search recovered from MAJIK.EXE. */

/* Opaque handle for whatever record hangs on a square's floor list. */
struct map_object {
    char opaque;
};

/* Eight-byte grid square (recomp/NAMING.md); only the floor-list slot
   at +0x00 is read here. */
struct map_cell {
    int floor_slot;                     /* +0x00: indexes the floor-list table (0x40ACA) */
    int creature_slot;                  /* +0x02: indexes the creature-list table (0x40ACE) */
    int record_slot;                    /* +0x04: indexes the record-list table (0x40AD2) */
    int terrain;                        /* +0x06: the square's kind word */
};

typedef struct map_cell map_row[50];

/* View of the game-state block at DS 4057 (flat 0x40570), down to the
   grid pointer at +0x108 (recomp/NAMING-catalog.md section 11). */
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
};

extern unsigned char actor_detach_error;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
/* The floor-list table at 0x40ACA (catalog section 9). */
#define object_table \
    (*(struct map_object far * far * far *)&actor_detach_error)
extern int random_below(int limit);
extern int position_in_bounds(int row, int column);

/* Random search for something lying near the given centre: throws darts
   inside a square reach that starts at 2 and widens by 2 after every 16
   in-bounds misses, answering the first square whose floor list is
   occupied, or null once the reach passes 16. */
struct map_object far *find_random_nearby_object(int far *center_row,
                                                 int far *center_column)
{
    int selected_column;
    int attempts;
    struct map_object far *result;
    register int radius;
    register int selected_row;

    result = 0;
    radius = 2;

    do {
        selected_row = radius - random_below(radius * 2 - 1) + *center_row;
        selected_column = radius - random_below(radius * 2 - 1) +
                          *center_column;
    } while (position_in_bounds(selected_row, selected_column) == 0);

    goto reset_attempts;

retry_check:
    if (attempts >= 16)
        goto grow_radius;

retry_position:
    selected_row = radius - random_below(radius * 2 - 1) + *center_row;
    selected_column = radius - random_below(radius * 2 - 1) +
                      *center_column;
    if (position_in_bounds(selected_row, selected_column) == 0)
        goto retry_position;
    attempts++;
    goto lookup_object;

grow_radius:
    radius += 2;

reset_attempts:
    attempts = 0;

lookup_object:
    if ((result = object_table[
             shared_map_state.grid[selected_row][selected_column]
                 .floor_slot]) != 0 ||
        radius >= 16) {
        if (result != 0)
            return result;
        return 0;
    }
    goto retry_check;
}
