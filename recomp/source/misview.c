#include "qapi.h"
#include "actors.h"
#include "gstate.h"

#define view_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(276))
#define view_height (*(int near *)QMAJIK_GAME_DATA_ADDRESS(14))
#define view_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(278))
#define view_width (*(int near *)QMAJIK_GAME_DATA_ADDRESS(12))

/* True when the record's square lies inside the shown view rectangle
   (image 0x5BB1; catalog WITHIN_VIEW). */
int record_is_in_view(qmajik_actor far *record)
{
    return record->row >= view_row &&
           record->row < view_row + view_height &&
           record->column >= view_column &&
           record->column < view_column + view_width;
}

/* True when a square lies inside the shown view rectangle (image
   0x5C03; catalog SQUARE_WITHIN_VIEW). */
int position_is_in_view(int row, int column)
{
    return row >= view_row &&
           row < view_row + view_height &&
           column >= view_column &&
           column < view_column + view_width;
}
