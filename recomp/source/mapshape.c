#include "gstate.h"
/* Walled-building outlines with rolled doors, recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the dungeon level is read here. The
   shared_map_state_record tag is renamed by mapall.c's shape_ define. */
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
    void far *grid;            /* +0x108: the 100x50 map grid (0x40678) */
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
extern int random_below(int limit);
extern int set_cell_kind();
extern int populate_terrain_cell();
extern int create_random_records();

/* The door placer (populate_terrain_cell, 1511:000D) is depth-gated at
   level 0x28: the builders pass 0x27 where a door must always land and
   0x29 where the placer's past-forty roll may skip it. */

/* Outline a ten-by-ten building: its walls are written walled (kind 3)
   and each wall square rolls a d20 under 2 for a door at depth 0x27.
   A doorless building gets one forced into the middle of each wall. */
int build_square_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + 1; row < base_row + 10; row++) {
        for (column = base_column + 1;
             column < base_column + 10;
             column++) {
            if (base_row + 1 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_a_door = 1;
                }
            }
            if (base_column + 1 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_a_door = 1;
                }
            }
            if (base_row + 9 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_a_door = 1;
                }
            }
            if (base_column + 9 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0) {
        populate_terrain_cell(base_row + 1, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 9, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 5, base_column + 1, 0x27);
        populate_terrain_cell(base_row + 5, base_column + 9, 0x27);
    }
    return 0;
}

/* Outline a twenty-by-ten building the same way, but its wall doors are
   rolled at depth 0x29 - past the placer's deep threshold, so some are
   skipped - while the four forced fallback doors use 0x27. */
int build_large_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + 1; row < base_row + 20; row++) {
        for (column = base_column + 1;
             column < base_column + 10;
             column++) {
            if (base_row + 1 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
            if (base_column + 1 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
            if (base_column + 9 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
            if (base_row + 19 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0) {
        populate_terrain_cell(base_row + 1, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 19, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 10, base_column + 1, 0x27);
        populate_terrain_cell(base_row + 10, base_column + 9, 0x27);
    }
    return 0;
}

/* Outline a six-by-six building - wall doors at depth 0x29, one forced
   fallback door at 0x27 - then drop a hoard (create_random_records, the
   dropper at 1511:172C) of level/5+1 pieces made at the dungeon level
   in its middle. */
int build_small_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + 1; row < base_row + 6; row++) {
        for (column = base_column + 1;
             column < base_column + 6;
             column++) {
            if (base_row + 1 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
            if (base_column + 1 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
            if (base_row + 5 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
            if (base_column + 5 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0)
        populate_terrain_cell(base_row + 3, base_column + 5, 0x27);

    create_random_records(shared_map_state.dungeon_level,
                  shared_map_state.dungeon_level / 5 + 1,
                  base_row + 3, base_column + 3);
    return 0;
}
