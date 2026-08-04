#include "gstate.h"
/* Two-pass map-area transformation recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[6];
    int kind;
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
    char unused_010c[0x14];
    int room_value;
};

#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int position_in_bounds(int row, int column);
extern int set_cell_kind();
extern int mark_cell_six();
extern int populate_terrain_cell();

int transform_map_area(int center_row, int center_column, int side)
{
    register int row;
    register int column;

    for (row = center_row - 5; row <= center_row + 5; ++row) {
        for (column = center_column - 5;
             column <= center_column + 5; ++column) {
            if (position_in_bounds(row, column) &&
                shared_map_state.map_cells[row][column].kind != 8)
                set_cell_kind(row, column, 3, 0);
        }
    }
    for (row = center_row - 4; row <= center_row + 4; ++row) {
        for (column = center_column - 4;
             column <= center_column + 4; ++column) {
            if (position_in_bounds(row, column) &&
                shared_map_state.map_cells[row][column].kind != 8)
                mark_cell_six(row, column, 0);
        }
    }
    if (shared_map_state.room_value == 1) {
        if (side == 0)
            populate_terrain_cell(center_row, center_column + 5,
                                shared_map_state.room_value);
        else
            populate_terrain_cell(center_row, center_column - 5,
                                shared_map_state.room_value);
    }
    return 0;
}
