/*
 * Scrambled-step helper recovered from MAJIK.EXE (MAJIK+0x5dc8).
 */

#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#include "majik.h"
#endif

extern int random_below(int upper);
extern int object_attempt_step(char far *actor, int direction);

/* When the hero's movement is scrambled (inploop.c finds a kind-0x89
   effect on its chain), a directed step becomes a step in a random
   non-centre direction; answers 1 when it took over the step. */
int prepare_direction(char far *actor, int scrambled)
{
    register int direction;

    direction = scrambled;
    if (direction == 0)
        return 0;
    while ((direction = random_below(9)) == 5)
        ;
    object_attempt_step(actor, direction);
    return 1;
}
