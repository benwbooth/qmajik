#include "gstate.h"
/* Random rectangular map carve recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. The map_cell/map_row/shared_map_state_record tags are
   renamed per-fragment by mapall.c's carve_* defines. */
struct map_cell {
    int floor_slot;    /* +0x00: indexes the floor list table at 0x40ACA */
    int creature_slot; /* +0x02: indexes the creature list table at 0x40ACE */
    int room_slot;     /* +0x04: indexes the record list table at 0x40AD2 */
    int terrain;       /* +0x06: square kind (2 marked, 3 walled, 6 plain, 8 carved) */
};

typedef struct map_cell map_row[50];

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */
struct shared_map_state_record {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[10];      /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];         /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[12];       /* +0x60: one-character glyph/echo string; extent undetermined */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char spare_state[0x92];    /* +0x6e: undetermined game-state bytes */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    map_row far *grid;         /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];     /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char spare_words[6];       /* +0x118: undetermined */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int rand(void);
extern int reset_square();
extern int set_square_kind();

/* Carve a rectangular room around a point (MAJIK+0x07F04; the mapall
   TU's carve_random_room): each edge spreads by its own d7+2, clamped
   to the map, and every square inside is reset to plain. Answers
   whether any square was already marked (kind 2). A depth roll (d30
   under the dungeon level) turns on pillar scatter: one inner square in
   ten is written carved (kind 8) instead, which the closing passes turn
   into a wall standing in the room. */
int carve_random_map_rectangle(int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_occupied;
    int scatter_pillars;
    register int row;
    register int column;

    if (rand() % 30 < shared_map_state.dungeon_level)
        scatter_pillars = 1;
    else
        scatter_pillars = 0;
    maximum_row = rand() % 7 + center_row + 2;
    maximum_row = maximum_row >= 98 ? 98 : maximum_row;
    minimum_row = center_row - 2 - rand() % 7;
    minimum_row = minimum_row <= 0 ? 1 : minimum_row;
    maximum_column = rand() % 7 + center_column + 2;
    maximum_column = maximum_column >= 48 ? 48 : maximum_column;
    minimum_column = center_column - 2 - rand() % 7;
    minimum_column = minimum_column <= 0 ? 1 : minimum_column;

    found_occupied = 0;
    for (row = minimum_row; row <= maximum_row; ++row) {
        for (column = minimum_column; column <= maximum_column; ++column) {
            if (shared_map_state.grid[row][column].terrain == 2)
                found_occupied = 1;
            reset_square(row, column, 0);
            if (scatter_pillars == 1 &&
                row > minimum_row && row < maximum_row &&
                column > minimum_column && column < maximum_column &&
                rand() % 10 < 1)
                set_square_kind(row, column, 8, 0);
        }
    }
    return found_occupied;
}
