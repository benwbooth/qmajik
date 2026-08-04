#include "gstate.h"
/* Random rectangular map carve recovered from MAJIK.EXE. */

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
extern int rand(void);
extern int mark_cell_six();
extern int set_cell_kind();

int carve_random_map_rectangle(int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_open_cell;
    int add_inner_marks;
    register int row;
    register int column;

    if (rand() % 30 < shared_map_state.room_value)
        add_inner_marks = 1;
    else
        add_inner_marks = 0;
    maximum_row = rand() % 7 + center_row + 2;
    maximum_row = maximum_row >= 98 ? 98 : maximum_row;
    minimum_row = center_row - 2 - rand() % 7;
    minimum_row = minimum_row <= 0 ? 1 : minimum_row;
    maximum_column = rand() % 7 + center_column + 2;
    maximum_column = maximum_column >= 48 ? 48 : maximum_column;
    minimum_column = center_column - 2 - rand() % 7;
    minimum_column = minimum_column <= 0 ? 1 : minimum_column;

    found_open_cell = 0;
    for (row = minimum_row; row <= maximum_row; ++row) {
        for (column = minimum_column; column <= maximum_column; ++column) {
            if (shared_map_state.map_cells[row][column].kind == 2)
                found_open_cell = 1;
            mark_cell_six(row, column, 0);
            if (add_inner_marks == 1 &&
                row > minimum_row && row < maximum_row &&
                column > minimum_column && column < maximum_column &&
                rand() % 10 < 1)
                set_cell_kind(row, column, 8, 0);
        }
    }
    return found_open_cell;
}
