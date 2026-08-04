#include "gstate.h"
/* Whole-grid clearing and border construction recovered from MAJIK.EXE. */

#ifndef QMAJIK_GRIDINIT_COMMON
#define QMAJIK_GRIDINIT_COMMON

extern int set_cell_state();
extern int set_cell_kind();
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int clear_all_cells(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            set_cell_state(row, column, 0);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int build_map_border(void)
{
    register int index;

    for (index = 0; index < 100; ++index) {
        set_cell_kind(index, 0, 8, current_level);
        set_cell_kind(index, 49, 8, current_level);
    }
    for (index = 0; index < 50; ++index) {
        set_cell_kind(0, index, 8, current_level);
        set_cell_kind(99, index, 8, current_level);
    }
    return 0;
}
#endif
