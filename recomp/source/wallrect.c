#include "qapi.h"
#include "qconst.h"
/* Write the fixed walled rectangle used by map generation. */

#ifndef __clang__
extern int set_square_kind();
#endif

/* Write the walled kind (3) over the fixed sixteen-by-fifteen block at
   rows 46..61, columns 6..20. No caller survives in the recovered
   source; the pass is kept because the original binary carries it. */
int wall_fixed_map_rectangle(void)
{
    int row;
    int column;

    for (row = QMAJIK_FIXED_WALL_TOP_ROW;
         row < QMAJIK_FIXED_WALL_BOTTOM_ROW_EXCLUSIVE;
         ++row)
        for (column = QMAJIK_FIXED_WALL_LEFT_COLUMN;
             column < QMAJIK_FIXED_WALL_RIGHT_COLUMN_EXCLUSIVE;
             ++column)
            set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
    return 0;
}
