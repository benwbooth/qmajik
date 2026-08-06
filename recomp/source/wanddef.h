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
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define confusion_shared \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)

extern unsigned char movement_and_startup_data;
#define direction_column_delta \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_row_delta ((int far *)&movement_and_startup_data)

#endif
