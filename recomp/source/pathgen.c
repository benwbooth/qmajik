#include "gstate.h"
/* Randomized terrain path generation recovered from MAJIK.EXE. */

extern int __abs__(int operand);

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   matters to the path. */
typedef struct qmajik_map_cell pathgen_row[QMAJIK_MAP_COLUMNS];

/*
 * Partial view of the game-state block at DGROUP 0x40570 (see
 * recomp/NAMING.md). The step tables are carved as nine-entry views;
 * direction 9 reads the tenth word just past each.
 */
struct pathgen_shared_state {
    char dgroup_prefix[10];    /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;   /* +0x0a: the level's rubble glyph word (0x4057A) */
    int view_width;            /* +0x0c: (0x4057C) */
    int view_height;           /* +0x0e: (0x4057E) */
    int column_steps[9];       /* +0x10: per-direction column deltas (0x40580) */
    char column_step_nine[2];  /* +0x22: the column table's tenth word, direction 9's step */
    int row_steps[9];          /* +0x24: per-direction row deltas (0x40594) */
    char row_step_nine[2];     /* +0x36: the row table's tenth word */
    char direction_ring[40];   /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[QMAJIK_GLYPH_ECHO_BYTES]; /* +0x60: one-character glyph string */
    char glyph_help_prefix[QMAJIK_GLYPH_HELP_PREFIX_BYTES]; /* +0x62: help-table prefix */
    int map_showing;           /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES];    /* +0x6e: help pointers and message-string storage */
    void far *wipe_tile;       /* +0x100: (0x40670) */
    void far *region_buffer;   /* +0x104: (0x40674) */
    pathgen_row far *grid;     /* +0x108: the 100x50 map grid (0x40678) */
    char reserved_runtime_pointer[4]; /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;      /* +0x110: (0x40680) */
    int view_top;              /* +0x114: (0x40684) */
    int view_left;             /* +0x116: (0x40686) */
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];       /* +0x118: view transition words through the scroll margin */
    int game_clock;            /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;         /* +0x120: "DunLev" (0x40690) */
};

#define pathgen_shared \
    (*(struct pathgen_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int position_in_bounds(int row, int column);
extern int pathgen_random(int limit);
extern int map_has_opposite_open_neighbors(int row, int column);
extern int place_door();
extern int mark_square();
extern int reset_square();

/* Dig a corridor from start to target, stepping one square at a time
   along the longer remaining axis (the mapall TU's
   carve_bresenham_corridor). Carving - marking each square occupied
   (kind 2) - only begins once the path first crosses a walled square
   (kind 3). Doors (place_door, the placer at 1511:000D) go
   on the first axis-flanked square, on one flanked walled square in
   door_rarity, and on the last flanked square when the path meets
   stop_kind and ends early. One walk in twenty also throws two sparks
   (d9 direction, 5 rerolled) beside every carved step. */
int generate_terrain_path(int start_row, int start_column,
                          int target_row, int target_column,
                          int stop_kind)
{
    int row_difference;
    int column_difference;
    int door_rarity;
    int throws_sparks;
    int direction;
    int flanked_row;
    int flanked_column;
    int spark_index;
    int carving;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    if (position_in_bounds(row, column) == 0 ||
        position_in_bounds(target_row, target_column) == 0)
        return 0;

    throws_sparks = 0;
    carving = 0;
    if (pathgen_random(20) < 2)
        throws_sparks = 1;

    /* Doors thin out with depth: one in 200/400/2000 below levels
       10/20/beyond, the same banding the vein walker uses. */
    if (pathgen_shared.dungeon_level < 10)
        door_rarity = 200;
    else if (pathgen_shared.dungeon_level < 20)
        door_rarity = 400;
    else
        door_rarity = 2000;

    row_difference = target_row - row;
    column_difference = target_column - column;
    flanked_row = 0;
    flanked_column = 0;
    while (row_difference != 0 || column_difference != 0) {
        if (map_has_opposite_open_neighbors(row, column) != 0 && carving != 0) {
            if (flanked_row == 0 && flanked_column == 0)
                place_door(row, column, pathgen_shared.dungeon_level);
            flanked_row = row;
            flanked_column = column;
        }

        if (carving != 0 && stop_kind != 0 &&
            pathgen_shared.grid[row][column].terrain == stop_kind) {
            place_door(flanked_row, flanked_column,
                              pathgen_shared.dungeon_level);
            return 0;
        }

        if (carving == 0 && pathgen_shared.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
            carving = 1;

        if (carving != 0 && pathgen_random(door_rarity) < 2 &&
            pathgen_shared.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED &&
            map_has_opposite_open_neighbors(row, column) != 0)
            place_door(row, column, pathgen_shared.dungeon_level);

        if (carving != 0)
            mark_square(row, column, pathgen_shared.dungeon_level);

        if (throws_sparks != 0 && carving != 0) {
            spark_index = 0;
            while (spark_index < 2) {
                do {
                    direction = pathgen_random(9);
                } while (direction == QMAJIK_DIRECTION_CENTER);
                while (position_in_bounds(
                           row + pathgen_shared.row_steps[direction],
                           column + pathgen_shared.column_steps[direction]) == 0) {
                    do {
                        direction = pathgen_random(9);
                    } while (direction == QMAJIK_DIRECTION_CENTER);
                }
                reset_square(
                    row + pathgen_shared.row_steps[direction],
                    column + pathgen_shared.column_steps[direction],
                    pathgen_shared.dungeon_level);
                spark_index++;
            }
        }

        if (column_difference == 0 ||
            (row_difference * 2) / column_difference != 0)
            row += row_difference / __abs__(row_difference);
        if (row_difference == 0 ||
            (column_difference * 2) / row_difference != 0)
            column += column_difference / __abs__(column_difference);
        row_difference = target_row - row;
        column_difference = target_column - column;
    }
    return 0;
}
