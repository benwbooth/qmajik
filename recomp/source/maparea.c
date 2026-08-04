#include "gstate.h"
/* Walled enclosure builder (eleven-by-eleven ring) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. The map_cell/map_row/shared_map_state_record tags are
   renamed per-fragment by mapall.c's area_* defines. */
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
extern int position_in_bounds(int row, int column);
extern int set_cell_kind();
extern int mark_cell_six();
extern int populate_terrain_cell();

/* Wall an eleven-by-eleven enclosure around a point (MAJIK+0x099E4; the
   shims' wall_enclosure): the outer box is written walled (kind 3) and
   the nine-by-nine inside reset to plain, so the wall that remains is
   the one-square ring between them; carved squares (kind 8) are left
   alone by both passes. On the first dungeon level only, an entrance
   (populate_terrain_cell, the placer at 1511:000D) lands in the middle
   of a side wall - column plus five when entrance_side is nought, minus
   five otherwise. */
int transform_map_area(int center_row, int center_column, int entrance_side)
{
    register int row;
    register int column;

    for (row = center_row - 5; row <= center_row + 5; ++row) {
        for (column = center_column - 5;
             column <= center_column + 5; ++column) {
            if (position_in_bounds(row, column) &&
                shared_map_state.grid[row][column].terrain != 8)
                set_cell_kind(row, column, 3, 0);
        }
    }
    for (row = center_row - 4; row <= center_row + 4; ++row) {
        for (column = center_column - 4;
             column <= center_column + 4; ++column) {
            if (position_in_bounds(row, column) &&
                shared_map_state.grid[row][column].terrain != 8)
                mark_cell_six(row, column, 0);
        }
    }
    if (shared_map_state.dungeon_level == 1) {
        if (entrance_side == 0)
            populate_terrain_cell(center_row, center_column + 5,
                                shared_map_state.dungeon_level);
        else
            populate_terrain_cell(center_row, center_column - 5,
                                shared_map_state.dungeon_level);
    }
    return 0;
}
