#include "qapi.h"
#include "gstate.h"
/* Walled-building outlines with rolled doors, recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int set_square_kind();
#endif
#ifndef __clang__
extern int place_door();
#endif
#ifndef __clang__
extern int drop_hoard();
#endif

/* The door placer (place_door, 1511:000D) is depth-gated at
   level 40: the builders pass 39 where a door must always land and 41
   where the placer's past-forty roll may skip it. */

/* Outline a ten-by-ten building: its walls are written walled (kind 3)
   and each wall square rolls a d20 under 2 for a forced-depth door.
   A doorless building gets one forced into the middle of each wall. */
int build_square_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + QMAJIK_BUILDING_EDGE_INSET;
         row < base_row + QMAJIK_SQUARE_BUILDING_SPAN; row++) {
        for (column = base_column + QMAJIK_BUILDING_EDGE_INSET;
             column < base_column + QMAJIK_SQUARE_BUILDING_SPAN;
             column++) {
            if (base_row + QMAJIK_BUILDING_EDGE_INSET == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_BUILDING_EDGE_INSET == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_row + QMAJIK_SQUARE_BUILDING_LAST == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_SQUARE_BUILDING_LAST == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0) {
        place_door(base_row + QMAJIK_BUILDING_EDGE_INSET,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_SQUARE_BUILDING_LAST,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   base_column + QMAJIK_BUILDING_EDGE_INSET,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   base_column + QMAJIK_SQUARE_BUILDING_LAST,
                   QMAJIK_FORCED_DOOR_DEPTH);
    }
    return 0;
}

/* Outline a twenty-by-ten building the same way, but its wall doors are
   rolled at depth 41 - past the placer's deep threshold, so some are
   skipped - while the four fallback doors use the forced depth. */
int build_large_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + QMAJIK_BUILDING_EDGE_INSET;
         row < base_row + QMAJIK_LARGE_BUILDING_SPAN; row++) {
        for (column = base_column + QMAJIK_BUILDING_EDGE_INSET;
             column < base_column + QMAJIK_SQUARE_BUILDING_SPAN;
             column++) {
            if (base_row + QMAJIK_BUILDING_EDGE_INSET == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_BUILDING_EDGE_INSET == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_SQUARE_BUILDING_LAST == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_row + QMAJIK_LARGE_BUILDING_LAST == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0) {
        place_door(base_row + QMAJIK_BUILDING_EDGE_INSET,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_LARGE_BUILDING_LAST,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_LARGE_BUILDING_MIDDLE,
                   base_column + QMAJIK_BUILDING_EDGE_INSET,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_LARGE_BUILDING_MIDDLE,
                   base_column + QMAJIK_SQUARE_BUILDING_LAST,
                   QMAJIK_FORCED_DOOR_DEPTH);
    }
    return 0;
}

/* Outline a six-by-six building with optional wall doors and one forced
   fallback door, then drop a hoard (drop_hoard, the
   dropper at 1511:172C) of level/5+1 pieces made at the dungeon level
   in its middle. */
int build_small_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + QMAJIK_BUILDING_EDGE_INSET;
         row < base_row + QMAJIK_SMALL_BUILDING_SPAN; row++) {
        for (column = base_column + QMAJIK_BUILDING_EDGE_INSET;
             column < base_column + QMAJIK_SMALL_BUILDING_SPAN;
             column++) {
            if (base_row + QMAJIK_BUILDING_EDGE_INSET == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_BUILDING_EDGE_INSET == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_row + QMAJIK_SMALL_BUILDING_LAST == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_SMALL_BUILDING_LAST == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0)
        place_door(base_row + QMAJIK_SMALL_BUILDING_MIDDLE,
                   base_column + QMAJIK_SMALL_BUILDING_LAST,
                   QMAJIK_FORCED_DOOR_DEPTH);

    drop_hoard(shared_game_state.dungeon_level,
                  shared_game_state.dungeon_level /
                      QMAJIK_SMALL_HOARD_DIVISOR +
                      QMAJIK_SMALL_HOARD_BASE,
                  base_row + QMAJIK_SMALL_BUILDING_MIDDLE,
                  base_column + QMAJIK_SMALL_BUILDING_MIDDLE);
    return 0;
}
