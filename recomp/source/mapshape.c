#include "gstate.h"
/* Rectangular map-feature builders recovered from MAJIK.EXE. */

struct shared_map_state_record {
    char unused_0000[0x120];
    int room_value;
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int limit);
extern int set_cell_kind();
extern int populate_terrain_cell();
extern int create_random_records();

int build_square_map_feature(int base_row, int base_column)
{
    int placed_random_feature;
    register int row;
    register int column;

    placed_random_feature = 0;
    for (row = base_row + 1; row < base_row + 10; row++) {
        for (column = base_column + 1;
             column < base_column + 10;
             column++) {
            if (base_row + 1 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_random_feature = 1;
                }
            }
            if (base_column + 1 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_random_feature = 1;
                }
            }
            if (base_row + 9 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_random_feature = 1;
                }
            }
            if (base_column + 9 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x27);
                    placed_random_feature = 1;
                }
            }
        }
    }

    if (placed_random_feature == 0) {
        populate_terrain_cell(base_row + 1, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 9, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 5, base_column + 1, 0x27);
        populate_terrain_cell(base_row + 5, base_column + 9, 0x27);
    }
    return 0;
}

int build_large_map_feature(int base_row, int base_column)
{
    int placed_random_feature;
    register int row;
    register int column;

    placed_random_feature = 0;
    for (row = base_row + 1; row < base_row + 20; row++) {
        for (column = base_column + 1;
             column < base_column + 10;
             column++) {
            if (base_row + 1 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
            if (base_column + 1 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
            if (base_column + 9 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
            if (base_row + 19 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
        }
    }

    if (placed_random_feature == 0) {
        populate_terrain_cell(base_row + 1, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 19, base_column + 5, 0x27);
        populate_terrain_cell(base_row + 10, base_column + 1, 0x27);
        populate_terrain_cell(base_row + 10, base_column + 9, 0x27);
    }
    return 0;
}

int build_small_map_feature(int base_row, int base_column)
{
    int placed_random_feature;
    register int row;
    register int column;

    placed_random_feature = 0;
    for (row = base_row + 1; row < base_row + 6; row++) {
        for (column = base_column + 1;
             column < base_column + 6;
             column++) {
            if (base_row + 1 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
            if (base_column + 1 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
            if (base_row + 5 == row) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
            if (base_column + 5 == column) {
                set_cell_kind(row, column, 3, 0);
                if (random_below(20) < 2) {
                    populate_terrain_cell(row, column, 0x29);
                    placed_random_feature = 1;
                }
            }
        }
    }

    if (placed_random_feature == 0)
        populate_terrain_cell(base_row + 3, base_column + 5, 0x27);

    create_random_records(shared_map_state.room_value,
                  shared_map_state.room_value / 5 + 1,
                  base_row + 3, base_column + 3);
    return 0;
}
