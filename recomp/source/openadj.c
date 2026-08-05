#include "qapi.h"
#include "gstate.h"
/* Three-direction open-cell predicate recovered from MAJIK.EXE. */

extern int far direction_columns[];
extern int far direction_rows[];

/* Per-direction step tables in the game-state block: +0x10 column steps,
   +0x24 row steps (catalog 11). */
#define direction_columns ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_rows ((int far *)(QMAJIK_GAME_DATA_BASE + 36U))
#ifdef QMAJIK_PATH_TRANSLATION_UNIT
#define cell_is_open has_four_kind_transitions
#else
#ifndef __clang__
extern int cell_is_open(int row, int column);
#endif
#endif

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
/* Numpad-direction opposites (10 - direction), at type bytes +6605. */
#define opposite_directions ((int near *)(QMAJIK_TYPE_BYTES + 6605))
#else
int opposite_directions[10] = {0, 9, 8, 7, 6, 5, 4, 3, 2, 1};
#endif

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
