#include "qapi.h"
#include "qconst.h"
/* Direction index from a row/column delta, recovered from MAJIK.EXE (MAJIK+0x4B4D). */

int __abs__(int operand);

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
/* The per-direction step tables at image 0x40580 / 0x40594. */
#define direction_columns (*(int near (*)[10])QMAJIK_GAME_DATA_ADDRESS(16))
#define direction_rows (*(int near (*)[10])QMAJIK_GAME_DATA_ADDRESS(36))
#else
int direction_columns[QMAJIK_DIRECTION_TABLE_ENTRIES];
int direction_rows[QMAJIK_DIRECTION_TABLE_ENTRIES];
#endif

/* Returns the keypad-style direction (1..9, never 5) whose row and
   column steps match the delta's signs, or 0 when none does. The scan
   only ever accepts matching row and column indexes. */
int direction_from_delta(int row_delta, int column_delta)
{
    register int row_direction;
    register int column_direction;
    int row_sign;
    int column_sign;

    if (row_delta == 0) {
        row_sign = 0;
    } else {
        row_sign = row_delta / __abs__(row_delta);
    }
    if (column_delta == 0) {
        column_sign = 0;
    } else {
        column_sign = column_delta / __abs__(column_delta);
    }
    for (row_direction = 1; row_direction < 10; ++row_direction) {
        for (column_direction = 1; column_direction < 10; ++column_direction) {
            if (direction_rows[row_direction] == row_sign &&
                direction_columns[column_direction] == column_sign &&
                row_direction == column_direction && row_direction != 5)
                return row_direction;
        }
    }
    return 0;
}
