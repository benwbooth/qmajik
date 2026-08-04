#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x09E77 (174E:2997).
 *
 * Builds the large dungeon layout, places and connects its macro-grid
 * features, normalizes terrain, and optionally enables floor scatter.
 */

#include <stdlib.h>

struct mapgen_cell {
    char unused[6];
    int terrain;
};

struct mapgen_row {
    struct mapgen_cell cells[50];
};

#define world_grid \
    (*(struct mapgen_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

extern int random_one_to(int limit);
extern int random_centered(int first, int second);
#ifndef QMAJIK_MAP_TRANSLATION_UNIT
extern void set_map_border_walls(void);
extern void carve_random_walk_corridors(void);
extern void walk_scatter_features(int count, int mode);
extern int carve_random_room(int column, int row);
extern int carve_circular_room(int column, int row);
extern int carve_disk_with_pillars(int column, int row);
extern int carve_directional_wedge(int column, int row,
                                   int first, int second);
extern int carve_rect_room_with_block(int column, int row);
extern int carve_spoke_room(int column, int row);
extern int carve_radial_wedges_and_scatter(int column, int row);
extern int carve_small_circular_room(int column, int row);
extern int carve_room_and_populate(int column, int row);
extern void carve_bresenham_corridor(int start_column, int start_row,
                                     int end_column, int end_row,
                                     int terrain);
extern void scatter_random_kind25_deductions(void);
extern void replace_cell_state_6_with_2(void);
extern void set_inner_cells_state_8_to_3(void);
extern void scatter_random_object_groups(void);
#endif

#ifdef QMAJIK_NATIVE_DATA_MAP
#define floor_scatter_enabled (*(int near *)((unsigned char near *)&nd001 + 70))
#else
int floor_scatter_enabled;
#endif

int generate_large_map(void)
{
    int room_present[20][20];
    int room_kind[20][20];
    int room_index;
    int feature;
    int column_position;
    int row_position;
    int candidate_row;
    int candidate_column;
    int candidate_index;
    int nearest_index;
    int any_connected;
    int rows;
    int columns;
    int row_positions[400];
    int column_positions[400];
    register int row;
    register int column;

    set_map_border_walls();
    floor_scatter_enabled = 0;
    row = random_one_to(4);
    switch (row) {
    case 1:
        carve_random_walk_corridors();
        break;
    case 2:
        walk_scatter_features(1, 0);
        break;
    case 3:
        walk_scatter_features(2, 0);
        break;
    case 4:
        walk_scatter_features(3, 0);
        break;
    }

    rows = 5;
    columns = 8;
    for (row = 0; row < rows; ++row) {
        for (column = 0; column < columns; ++column) {
            room_kind[row][column] = 0;
            room_present[row][column] = 0;
        }
    }

    room_index = random_centered(20, 20);
    for (row = 0; row < room_index; ++row)
        room_present[rand() % rows][rand() % columns] = 1;

    room_index = 0;
    for (row = 0; row < rows; ++row) {
        for (column = 0; column < columns; ++column) {
            if (room_present[row][column] == 1) {
                row_positions[room_index] = row * 9;
                row_positions[room_index] =
                    row_positions[room_index] > 44 ?
                        44 : row_positions[room_index];
                row_position = row_positions[room_index] =
                    row_positions[room_index] <= 6 ?
                        6 : row_positions[room_index];

                column_positions[room_index] = column * 13;
                column_positions[room_index] =
                    column_positions[room_index] > 94 ?
                        94 : column_positions[room_index];
                column_position = column_positions[room_index] =
                    column_positions[room_index] <= 6 ?
                        6 : column_positions[room_index];

                feature = random_one_to(9);
                switch (feature) {
                case 1:
                    room_kind[row][column] =
                        carve_random_room(column_position, row_position);
                    break;
                case 2:
circular_room:
                    room_kind[row][column] =
                        carve_circular_room(column_position, row_position);
                    break;
                case 3:
                    room_kind[row][column] =
                        carve_disk_with_pillars(column_position, row_position);
                    break;
                case 4:
                    room_kind[row][column] = carve_directional_wedge(
                        column_position, row_position, 0, 0);
                    break;
                case 5:
                    room_kind[row][column] = carve_rect_room_with_block(
                        column_position, row_position);
                    break;
                case 6:
                    room_kind[row][column] =
                        carve_spoke_room(column_position, row_position);
                    break;
                case 7:
                    room_kind[row][column] =
                        carve_radial_wedges_and_scatter(column_position,
                                                        row_position);
                    break;
                case 8:
                    room_kind[row][column] =
                        carve_small_circular_room(column_position,
                                                  row_position);
                    break;
                case 9:
                    if (current_level <= 7)
                        goto circular_room;
                    room_kind[row][column] =
                        carve_room_and_populate(column_position, row_position);
                    break;
                }
            }
            ++room_index;
        }
    }

    any_connected = 0;
    for (row = 0; row < rows; ++row) {
        for (column = 0; column < columns; ++column) {
            if (room_present[row][column] == 1 &&
                room_kind[row][column] == 1)
                any_connected = 1;
        }
    }

    if (any_connected == 0) {
        room_index = 0;
        for (row = 0; row < rows; ++row) {
            for (column = 0; column < columns; ++column) {
                if (room_present[row][column] == 1) {
                    do {
                        candidate_row = rand() % 96 + 2;
                        candidate_column = rand() % 46 + 2;
                    } while (world_grid[candidate_row]
                                 .cells[candidate_column].terrain != 2);
                    carve_bresenham_corridor(
                        column_positions[room_index],
                        row_positions[room_index], candidate_row,
                        candidate_column, 2);
                    room_kind[row][column] = 1;
                    goto connect_isolated;
                }
                ++room_index;
            }
        }
    }

connect_isolated:
    room_index = 0;
    for (row = 0; row < rows; ++row) {
        for (column = 0; column < columns; ++column) {
            if (room_present[row][column] == 1 &&
                room_kind[row][column] == 0) {
                nearest_index = -1;
                candidate_index = 0;
                for (candidate_row = 0; candidate_row < rows;
                     ++candidate_row) {
                    for (candidate_column = 0;
                         candidate_column < columns;
                         ++candidate_column) {
                        if (room_present[candidate_row][candidate_column] == 1 &&
                            room_kind[candidate_row][candidate_column] == 1 &&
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
                    row_positions[nearest_index], 2);
            }
            ++room_index;
        }
    }

    if (current_level > 20)
        scatter_random_kind25_deductions();
    replace_cell_state_6_with_2();
    set_inner_cells_state_8_to_3();
    if (current_level > 10 && random_one_to(40) < 4) {
        floor_scatter_enabled = 1;
        scatter_random_object_groups();
    }
    return 0;
}
