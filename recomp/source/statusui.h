#ifndef QMAJIK_STATUS_UI_TYPES_H
#define QMAJIK_STATUS_UI_TYPES_H

#include "gstate.h"

/* One actor state/mode mask and its master-definition display name. */
typedef struct qmajik_status_flag_condition {
    unsigned int mask;
    unsigned int descriptor;
} qmajik_status_flag_condition;

#endif
