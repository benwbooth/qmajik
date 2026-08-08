#ifndef QMAJIK_POSITION_EXECUTION_INTERNALS_H
#define QMAJIK_POSITION_EXECUTION_INTERNALS_H

typedef int (far *position_handler)();

#include "typeview.h"

#define position_action_definitions \
    type_catalog.action_definitions
#define position_handlers \
    ((position_handler near *)type_catalog.effect_handlers)

#define position_shared shared_game_state

#endif
