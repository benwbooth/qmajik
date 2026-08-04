/*
 * Turbo C recovery of the direction-preparation helper at MAJIK+0x05dc8.
 */

#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#include "majik.h"
#endif

extern int random_below(int upper);
extern int object_attempt_step(char far *actor, int direction);

int prepare_direction(char far *actor, int record_present)
{
    register int direction;

    direction = record_present;
    if (direction == 0)
        return 0;
    while ((direction = random_below(9)) == 5)
        ;
    object_attempt_step(actor, direction);
    return 1;
}
