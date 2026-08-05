#include "qapi.h"
/* Random open-position search recovered from MAJIK.EXE. */

#ifndef __clang__
extern int cell_accepts_object(int row, int column);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

/* "fnc1" - the placement search's leftover debug marker (catalog
   section 10, GIVING_UP_TEXT). */
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define findspot_failure_message ((char near *)&bestiary_data + 16866)
#else
#define findspot_failure_message "fnc1"
#endif

/* Finds an open square near *row/*column, or answers 1 immediately when
   the given square accepts.  Throws darts inside a square reach that
   starts at 2 and widens by 2 after every 32 misses (catalog section
   10: FIRST_REACH, WIDER_BY, TRIES_PER_REACH, REACH_CAP 0x41).  On
   success writes the square back and answers 1; past the reach cap it
   prints "fnc1", zeroes the position, and answers 0. */
int find_open_position(int far *row, int far *column)
{
    register int radius;
    register int candidate_row;
    int candidate_column;
    int attempts;

    if (cell_accepts_object(*row, *column) != 0)
        return 1;
    radius = 2;
    candidate_row = radius - random_below(radius * 2 - 1) + *row;
    candidate_column = radius - random_below(radius * 2 - 1) + *column;
    attempts = 0;
    while (cell_accepts_object(candidate_row, candidate_column) == 0 &&
           radius < 65) {
        if (attempts < 32) {
            candidate_row = radius - random_below(radius * 2 - 1) + *row;
            candidate_column =
                radius - random_below(radius * 2 - 1) + *column;
            ++attempts;
        } else {
            radius += 2;
            attempts = 0;
        }
    }
    if (radius < 65) {
        *row = candidate_row;
        *column = candidate_column;
        return 1;
    }
    write_message_line(findspot_failure_message);
    *row = 0;
    *column = 0;
    return 0;
}
