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

extern struct shared_map_state_record shared_map_state;
extern int position_in_bounds(int row, int column);
extern void mark_map_position(int row, int column, int kind, int value);
extern void clear_map_position(int row, int column, int value);
extern void place_room_boundary(int row, int column, int room_value);

int transform_map_area(int center_row, int center_column, int side)
{
    register int row;
    register int column;

    for (row = center_row - 5; row <= center_row + 5; ++row) {
        for (column = center_column - 5;
             column <= center_column + 5; ++column) {
            if (position_in_bounds(row, column) &&
                shared_map_state.map_cells[row][column].kind != 8)
                mark_map_position(row, column, 3, 0);
        }
    }
    for (row = center_row - 4; row <= center_row + 4; ++row) {
        for (column = center_column - 4;
             column <= center_column + 4; ++column) {
            if (position_in_bounds(row, column) &&
                shared_map_state.map_cells[row][column].kind != 8)
                clear_map_position(row, column, 0);
        }
    }
    if (shared_map_state.room_value == 1) {
        if (side == 0)
            place_room_boundary(center_row, center_column + 5,
                                shared_map_state.room_value);
        else
            place_room_boundary(center_row, center_column - 5,
                                shared_map_state.room_value);
    }
    return 0;
}
