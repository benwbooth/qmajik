#include "qapi.h"
#include "gstate.h"
/* Three-direction open-cell predicate recovered from MAJIK.EXE. */

extern int far direction_columns[];
extern int far direction_rows[];

/* Per-direction step tables in the game-state block: +0x10 column steps,
   +0x24 row steps (catalog 11). */
#define direction_columns ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_rows ((int far *)(QMAJIK_GAME_DATA_BASE + 36U))
#define cell_is_open has_four_kind_transitions

#include "typeview.h"
/* Numpad-direction opposites (10 - direction), at type bytes +6605. */
#define opposite_directions \
    ((int near *)(QMAJIK_TYPE_BYTES + \
                  QMAJIK_TYPE_OPPOSITE_DIRECTION_TABLE_OFFSET))

/* Return 1 when at least two of three cells pass the open test: the
   cell itself and its neighbours toward `direction` and its opposite. */
int has_two_open_directions(row, column, direction)
int row;
int column;
int direction;
{
    register int count;
    register int test_direction;

    test_direction = direction;
    count = 0;
    count += cell_is_open(row, column);
    count += cell_is_open(
        row + direction_rows[test_direction],
        column + direction_columns[test_direction]);
    count += cell_is_open(
        row + direction_rows[opposite_directions[test_direction]],
        column + direction_columns[opposite_directions[test_direction]]);
    count = count < 2 ? 0 : 1;
    return count;
}
