#include "qapi.h"
#include "actors.h"
/* Choose a walkable direction away from a target (MAJIK+0x4BE1). */

#ifndef QMAJIK_DIRECTION_TRANSLATION_UNIT
extern int direction_columns[QMAJIK_DIRECTION_TABLE_ENTRIES];
extern int direction_rows[QMAJIK_DIRECTION_TABLE_ENTRIES];
#ifndef __clang__
extern int far direction_from_delta(int row_delta, int column_delta);
#endif
#endif
#ifndef __clang__
extern int far cell_accepts_object();
#endif
#ifndef __clang__
extern int far rand(void);
#endif

/* Picks the direction pointing from the target toward the actor (that
   is, directly away from the target). While the square one step that
   way refuses the record, rerolls up to sixteen times -- the reroll
   spins until its odd d9-doubled draw lands on five, so every retry
   yields direction 5. Answers the direction, or 0 after sixteen
   failures. */
int choose_direction_away(qmajik_actor far *actor,
                          qmajik_actor far *target)
{
    int row_delta;
    int column_delta;
    int direction;
    int attempts;

    row_delta = actor->row - target->row;
    column_delta = actor->column - target->column;
    direction = direction_from_delta(row_delta, column_delta);
    attempts = 0;
    while (cell_accepts_object(actor->row + direction_rows[direction],
                               actor->column + direction_columns[direction]) == 0
           && attempts < QMAJIK_DIRECTION_RETRY_LIMIT) {
        while ((direction = (rand() % QMAJIK_DIRECTION_ROLL_FACES) *
                             QMAJIK_DIRECTION_ROLL_MULTIPLIER +
                             QMAJIK_DIRECTION_ROLL_BASE) !=
               QMAJIK_DIRECTION_CENTER)
            ;
        ++attempts;
    }
    if (attempts < QMAJIK_DIRECTION_RETRY_LIMIT)
        return direction;
    return 0;
}
