#include "qapi.h"
#include "gstate.h"
/* Whole-grid flooding and border walling recovered from MAJIK.EXE. */

#ifndef QMAJIK_GRIDINIT_COMMON
#define QMAJIK_GRIDINIT_COMMON

#ifndef __clang__
extern int mark_square();
#endif
#ifndef __clang__
extern int set_square_kind();
#endif
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Flood the whole 100x50 grid open: mark_square marks every square
   occupied floor (kind 2); its extra argument is ignored by the
   callee. */
int clear_all_cells(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            mark_square(row, column, 0);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Wall the border (MAJIK+0x097C6; the shims' wall_the_border, the
   mapall TU's set_map_border_walls): write the carved-wall kind (8)
   along all four edges. The dungeon level rides along as an extra
   argument the callee ignores. */
int wall_the_border(void)
{
    register int index;

    for (index = 0; index < 100; ++index) {
        set_square_kind(index, 0, 8, current_level);
        set_square_kind(index, QMAJIK_LAST_MAP_COLUMN,
                        QMAJIK_TERRAIN_WALL, current_level);
    }
    for (index = 0; index < 50; ++index) {
        set_square_kind(0, index, 8, current_level);
        set_square_kind(QMAJIK_LAST_MAP_ROW, index,
                        QMAJIK_TERRAIN_WALL, current_level);
    }
    return 0;
}
#endif
