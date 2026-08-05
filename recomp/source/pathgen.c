#include "qapi.h"
#include "gstate.h"
/* Randomized terrain path generation recovered from MAJIK.EXE. */

#ifndef __clang__
extern int __abs__(int operand);
#endif

/*
 * Partial view of the game-state block at DGROUP 0x40570 (see
 * recomp/NAMING.md). The step tables are carved as nine-entry views;
 * direction 9 reads the tenth word just past each.
 */

#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int pathgen_random(int limit);
#endif
#ifndef __clang__
extern int map_has_opposite_open_neighbors(int row, int column);
#endif
#ifndef __clang__
extern int place_door();
#endif
#ifndef __clang__
extern int mark_square();
#endif
#ifndef __clang__
extern int reset_square();
#endif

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
    if (shared_game_state.dungeon_level < 10)
        door_rarity = 200;
    else if (shared_game_state.dungeon_level < 20)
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
                place_door(row, column, shared_game_state.dungeon_level);
            flanked_row = row;
            flanked_column = column;
        }

        if (carving != 0 && stop_kind != 0 &&
            shared_game_state.grid[row][column].terrain == stop_kind) {
            place_door(flanked_row, flanked_column,
                              shared_game_state.dungeon_level);
            return 0;
        }

        if (carving == 0 && shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
            carving = 1;

        if (carving != 0 && pathgen_random(door_rarity) < 2 &&
            shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED &&
            map_has_opposite_open_neighbors(row, column) != 0)
            place_door(row, column, shared_game_state.dungeon_level);

        if (carving != 0)
            mark_square(row, column, shared_game_state.dungeon_level);

        if (throws_sparks != 0 && carving != 0) {
            spark_index = 0;
            while (spark_index < 2) {
                do {
                    direction = pathgen_random(9);
                } while (direction == QMAJIK_DIRECTION_CENTER);
                while (position_in_bounds(
                           row + shared_game_state.row_steps[direction],
                           column + shared_game_state.column_steps[direction]) == 0) {
                    do {
                        direction = pathgen_random(9);
                    } while (direction == QMAJIK_DIRECTION_CENTER);
                }
                reset_square(
                    row + shared_game_state.row_steps[direction],
                    column + shared_game_state.column_steps[direction],
                    shared_game_state.dungeon_level);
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
