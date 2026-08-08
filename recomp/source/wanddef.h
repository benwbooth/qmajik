#ifndef QMAJIK_WANDERING_INTERNALS_H
#define QMAJIK_WANDERING_INTERNALS_H

#include "qapi.h"
#include "gstate.h"
#include "statdata.h"

enum wandering_rule {
    WANDERING_NOTICE_ROLL_FACES = 20,
    WANDERING_NOTICE_ROLL_SUCCESS_COUNT = 2,
    WANDERING_DIRECTION_ROLL_FACES = 9,
    WANDERING_TURN_ROLL_FACES = 100,
    WANDERING_TURN_ROLL_MINIMUM = 21,
    WANDERING_DIRECTION_ATTEMPT_LIMIT = 10
};

#define wandering_grid \
    shared_game_state.grid
#define confusion_shared \
    shared_game_state

#endif
