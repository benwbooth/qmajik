#include "qapi.h"
#include "actors.h"
#include "gstate.h"

extern unsigned char movement_and_startup_data;
#define direction_columns ((int far *)(&movement_and_startup_data - 20))
#define direction_rows ((int far *)(&movement_and_startup_data))

/* Step a square `distance` cells along a direction and clamp the result
   toward the playable area.  (Sic: the original writes the row cell
   when the column overflows high, and re-checks the row instead of the
   column on the low side.) */
int offset_position(int row, int column, int far *answer_row,
                    int far *answer_column, int distance, int direction)
{
    *answer_row = direction_rows[direction] * distance + row;
    *answer_column = direction_columns[direction] * distance + column;
    if (*answer_row >= 99)
        *answer_row = 98;
    if (*answer_row <= 0)
        *answer_row = 1;
    if (*answer_column >= 49)
        *answer_row = 48;
    if (*answer_row <= 0)
        *answer_row = 1;
    return 0;
}
