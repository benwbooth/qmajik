#include "qapi.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x09E77 (174E:2997).
 *
 * Builds the varied dungeon layout: a corridor pass, a five-by-eight
 * lattice of rolled room shapes, corridors joining what did not land on
 * anything, and the closing terrain passes.
 *
 * This function is laid out in screen terms: its lattice rows span the
 * grid's 50-wide axis and its lattice columns the 100-long axis, while
 * the grid helpers call the 100-long axis "row" - so row_positions feed
 * the callees' column arguments and column_positions their row
 * arguments at every call.
 */

#include <stdlib.h>

enum mapgen_layout {
    MAPGEN_FLOOR_SCATTER_FLAG_OFFSET = 70,
    MAPGEN_LATTICE_ROWS = 5,
    MAPGEN_LATTICE_COLUMNS = 8,
    MAPGEN_ROW_SPACING = 9,
    MAPGEN_COLUMN_SPACING = 13,
    MAPGEN_MINIMUM_ROOM_CENTER = 6,
    MAPGEN_MAXIMUM_ROW_CENTER = 44,
    MAPGEN_MAXIMUM_COLUMN_CENTER = 94,
    MAPGEN_RANDOM_ROW_RANGE = 96,
    MAPGEN_RANDOM_COLUMN_RANGE = 46,
    MAPGEN_RANDOM_POSITION_BASE = 2
};

enum mapgen_corridor_style {
    MAPGEN_CORRIDOR_STYLE_ROLL = 4,
    MAPGEN_BOUNCING_CORRIDORS = 1,
    MAPGEN_ROOK_VEINS = 2,
    MAPGEN_BISHOP_VEINS = 3,
    MAPGEN_ALL_DIRECTION_VEINS = 4,
    MAPGEN_VEIN_WALK_DEFAULT_MODE = 0,
    MAPGEN_ROOK_WALK_DIRECTIONS = 1,
    MAPGEN_BISHOP_WALK_DIRECTIONS = 2,
    MAPGEN_ALL_WALK_DIRECTIONS = 3
};

enum mapgen_room_shape {
    MAPGEN_ROOM_SHAPE_ROLL = 9,
    MAPGEN_RECTANGULAR_ROOM = 1,
    MAPGEN_CIRCULAR_ROOM = 2,
    MAPGEN_PILLARED_DISK_ROOM = 3,
    MAPGEN_DIRECTIONAL_WEDGE_ROOM = 4,
    MAPGEN_BLOCKED_RECTANGULAR_ROOM = 5,
    MAPGEN_SPOKE_ROOM = 6,
    MAPGEN_RADIAL_WEDGE_ROOM = 7,
    MAPGEN_SMALL_CIRCULAR_ROOM = 8,
    MAPGEN_POPULATED_ROOM = 9,
    MAPGEN_POPULATED_ROOM_MINIMUM_LEVEL = 7
};

enum mapgen_rule {
    MAPGEN_ROOM_PLAN_CENTER = 20,
    MAPGEN_ROOM_PLAN_WIDTH = 20,
    MAPGEN_DARK_ROOM_MINIMUM_LEVEL = 20,
    MAPGEN_FLOOR_SCATTER_MINIMUM_LEVEL = 10,
    MAPGEN_FLOOR_SCATTER_ROLL = 40,
    MAPGEN_FLOOR_SCATTER_LIMIT = 4
};

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
#define world_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

#ifndef __clang__
extern int random_one_to(int limit);
#endif
#ifndef __clang__
extern int centred_roll(int base, int width);
#endif
#ifndef QMAJIK_MAP_TRANSLATION_UNIT
#ifndef __clang__
extern void set_map_border_walls(void);
#endif
#ifndef __clang__
extern void carve_random_walk_corridors(void);
#endif
#ifndef __clang__
extern void walk_scatter_features(int count, int mode);
#endif
#ifndef __clang__
extern int carve_random_room(int column, int row);
#endif
#ifndef __clang__
extern int carve_circular_room(int column, int row);
#endif
#ifndef __clang__
extern int carve_disk_with_pillars(int column, int row);
#endif
#ifndef __clang__
extern int carve_directional_wedge(int column, int row,
                                   int direction, int size);
#endif
#ifndef __clang__
extern int carve_rect_room_with_block(int column, int row);
#endif
#ifndef __clang__
extern int carve_spoke_room(int column, int row);
#endif
#ifndef __clang__
extern int carve_radial_wedges_and_scatter(int column, int row);
#endif
#ifndef __clang__
extern int carve_small_circular_room(int column, int row);
#endif
#ifndef __clang__
extern int carve_room_and_populate(int column, int row);
#endif
#ifndef __clang__
extern void carve_bresenham_corridor(int start_column, int start_row,
                                     int end_column, int end_row,
                                     int terrain);
#endif
#ifndef __clang__
extern void scatter_random_kind25_deductions(void);
#endif
#ifndef __clang__
extern void replace_cell_state_6_with_2(void);
#endif
#ifndef __clang__
extern void set_inner_cells_state_8_to_3(void);
#endif
#ifndef __clang__
extern void scatter_random_object_groups(void);
#endif
#endif

/* Cleared for every map and set only when the object groups are
   scattered over the floor. */
#ifdef QMAJIK_NATIVE_DATA_MAP
#define floor_scatter_enabled \
    (*(int near *)((unsigned char near *)&map_data_base + \
                   MAPGEN_FLOOR_SCATTER_FLAG_OFFSET))
#else
int floor_scatter_enabled;
#endif

/* Build the varied dungeon (the mapall TU's build_varied_map). After
   the border, a d4 picks the corridor pass: the bouncing maze, or a
   vein walk in one of its three styles (rook-wise, bishop-wise, any of
   nine). A centred roll of twenty around twenty plans that many rooms
   on the five-by-eight lattice (duplicates collapse); each planned room
   clamps its position into the map and rolls a d9 shape - rectangle,
   wide circle blast, two-pass circle, bent corridor, carve-and-shrink
   room, star blast, four corridor arms with a hoard, close circle
   blast, or (past level seven) the stocked enclosure. Every shape
   answers whether it touched something already dug; if none did, the
   first planned room is tied by corridor to a random marked square,
   and every untouched room is then tied to its nearest connected
   neighbour. The closing passes darken rooms past level twenty
   (scatter_random_kind25_deductions binds to the darkening pass), fold
   plain squares to open floor, open the inner carved walls, and - past
   level ten, three times in forty - scatter the floor object groups. */
int generate_large_map(void)
{
    int room_planned[QMAJIK_ROOM_PLAN_DIMENSION][QMAJIK_ROOM_PLAN_DIMENSION];
    int room_connected[QMAJIK_ROOM_PLAN_DIMENSION][QMAJIK_ROOM_PLAN_DIMENSION];
    int room_index;
    int room_shape;
    int column_position;
    int row_position;
    int candidate_row;
    int candidate_column;
    int candidate_index;
    int nearest_index;
    int any_connected;
    int lattice_rows;
    int lattice_columns;
    int row_positions[QMAJIK_ROOM_PLAN_CAPACITY];
    int column_positions[QMAJIK_ROOM_PLAN_CAPACITY];
    register int row;
    register int column;

    set_map_border_walls();
    floor_scatter_enabled = 0;
    /* The style roll lands in the row register, as the original has it. */
    row = random_one_to(MAPGEN_CORRIDOR_STYLE_ROLL);
    switch (row) {
    case MAPGEN_BOUNCING_CORRIDORS:
        carve_random_walk_corridors();
        break;
    case MAPGEN_ROOK_VEINS:
        walk_scatter_features(MAPGEN_ROOK_WALK_DIRECTIONS,
                              MAPGEN_VEIN_WALK_DEFAULT_MODE);
        break;
    case MAPGEN_BISHOP_VEINS:
        walk_scatter_features(MAPGEN_BISHOP_WALK_DIRECTIONS,
                              MAPGEN_VEIN_WALK_DEFAULT_MODE);
        break;
    case MAPGEN_ALL_DIRECTION_VEINS:
        walk_scatter_features(MAPGEN_ALL_WALK_DIRECTIONS,
                              MAPGEN_VEIN_WALK_DEFAULT_MODE);
        break;
    }

    lattice_rows = MAPGEN_LATTICE_ROWS;
    lattice_columns = MAPGEN_LATTICE_COLUMNS;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            room_connected[row][column] = 0;
            room_planned[row][column] = 0;
        }
    }

    room_index = centred_roll(MAPGEN_ROOM_PLAN_CENTER,
                              MAPGEN_ROOM_PLAN_WIDTH);
    for (row = 0; row < room_index; ++row)
        room_planned[rand() % lattice_rows][rand() % lattice_columns] = 1;

    room_index = 0;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            if (room_planned[row][column] == 1) {
                row_positions[room_index] = row * MAPGEN_ROW_SPACING;
                row_positions[room_index] =
                    row_positions[room_index] > MAPGEN_MAXIMUM_ROW_CENTER ?
                        MAPGEN_MAXIMUM_ROW_CENTER : row_positions[room_index];
                row_position = row_positions[room_index] =
                    row_positions[room_index] <= MAPGEN_MINIMUM_ROOM_CENTER ?
                        MAPGEN_MINIMUM_ROOM_CENTER : row_positions[room_index];

                column_positions[room_index] =
                    column * MAPGEN_COLUMN_SPACING;
                column_positions[room_index] =
                    column_positions[room_index] >
                            MAPGEN_MAXIMUM_COLUMN_CENTER ?
                        MAPGEN_MAXIMUM_COLUMN_CENTER :
                        column_positions[room_index];
                column_position = column_positions[room_index] =
                    column_positions[room_index] <=
                            MAPGEN_MINIMUM_ROOM_CENTER ?
                        MAPGEN_MINIMUM_ROOM_CENTER :
                        column_positions[room_index];

                room_shape = random_one_to(MAPGEN_ROOM_SHAPE_ROLL);
                switch (room_shape) {
                case MAPGEN_RECTANGULAR_ROOM:
                    room_connected[row][column] =
                        carve_random_room(column_position, row_position);
                    break;
                case MAPGEN_CIRCULAR_ROOM:
circular_room:
                    room_connected[row][column] =
                        carve_circular_room(column_position, row_position);
                    break;
                case MAPGEN_PILLARED_DISK_ROOM:
                    room_connected[row][column] =
                        carve_disk_with_pillars(column_position, row_position);
                    break;
                case MAPGEN_DIRECTIONAL_WEDGE_ROOM:
                    room_connected[row][column] = carve_directional_wedge(
                        column_position, row_position, 0, 0);
                    break;
                case MAPGEN_BLOCKED_RECTANGULAR_ROOM:
                    room_connected[row][column] = carve_rect_room_with_block(
                        column_position, row_position);
                    break;
                case MAPGEN_SPOKE_ROOM:
                    room_connected[row][column] =
                        carve_spoke_room(column_position, row_position);
                    break;
                case MAPGEN_RADIAL_WEDGE_ROOM:
                    room_connected[row][column] =
                        carve_radial_wedges_and_scatter(column_position,
                                                        row_position);
                    break;
                case MAPGEN_SMALL_CIRCULAR_ROOM:
                    room_connected[row][column] =
                        carve_small_circular_room(column_position,
                                                  row_position);
                    break;
                case MAPGEN_POPULATED_ROOM:
                    if (current_level <= MAPGEN_POPULATED_ROOM_MINIMUM_LEVEL)
                        goto circular_room;
                    room_connected[row][column] =
                        carve_room_and_populate(column_position, row_position);
                    break;
                }
            }
            ++room_index;
        }
    }

    any_connected = 0;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            if (room_planned[row][column] == 1 &&
                room_connected[row][column] == 1)
                any_connected = 1;
        }
    }

    if (any_connected == 0) {
        room_index = 0;
        for (row = 0; row < lattice_rows; ++row) {
            for (column = 0; column < lattice_columns; ++column) {
                if (room_planned[row][column] == 1) {
                    do {
                        candidate_row = rand() % MAPGEN_RANDOM_ROW_RANGE +
                                        MAPGEN_RANDOM_POSITION_BASE;
                        candidate_column =
                            rand() % MAPGEN_RANDOM_COLUMN_RANGE +
                            MAPGEN_RANDOM_POSITION_BASE;
                    } while (world_grid[candidate_row]
                                 .cells[candidate_column].terrain != QMAJIK_TERRAIN_OCCUPIED);
                    carve_bresenham_corridor(
                        column_positions[room_index],
                        row_positions[room_index], candidate_row,
                        candidate_column, QMAJIK_TERRAIN_OCCUPIED);
                    room_connected[row][column] = 1;
                    goto connect_isolated;
                }
                ++room_index;
            }
        }
    }

connect_isolated:
    room_index = 0;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            if (room_planned[row][column] == 1 &&
                room_connected[row][column] == 0) {
                nearest_index = -1;
                candidate_index = 0;
                for (candidate_row = 0; candidate_row < lattice_rows;
                     ++candidate_row) {
                    for (candidate_column = 0;
                         candidate_column < lattice_columns;
                         ++candidate_column) {
                        if (room_planned[candidate_row][candidate_column] == 1 &&
                            room_connected[candidate_row][candidate_column] == 1 &&
                            (nearest_index == -1 ||
                             abs(column_positions[candidate_index] -
                                 column_positions[room_index]) +
                                     abs(row_positions[candidate_index] -
                                         row_positions[room_index]) <
                                 abs(column_positions[nearest_index] -
                                     column_positions[room_index]) +
                                     abs(row_positions[nearest_index] -
                                         row_positions[room_index])))
                            nearest_index = candidate_index;
                        ++candidate_index;
                    }
                }
                carve_bresenham_corridor(
                    column_positions[room_index], row_positions[room_index],
                    column_positions[nearest_index],
                    row_positions[nearest_index],
                    QMAJIK_TERRAIN_OCCUPIED);
            }
            ++room_index;
        }
    }

    if (current_level > MAPGEN_DARK_ROOM_MINIMUM_LEVEL)
        scatter_random_kind25_deductions();
    replace_cell_state_6_with_2();
    set_inner_cells_state_8_to_3();
    if (current_level > MAPGEN_FLOOR_SCATTER_MINIMUM_LEVEL &&
        random_one_to(MAPGEN_FLOOR_SCATTER_ROLL) <
            MAPGEN_FLOOR_SCATTER_LIMIT) {
        floor_scatter_enabled = 1;
        scatter_random_object_groups();
    }
    return 0;
}
