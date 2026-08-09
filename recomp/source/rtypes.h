#ifndef QMAJIK_RECORD_FILTER_TYPES_H
#define QMAJIK_RECORD_FILTER_TYPES_H

/* Shared helper result used by the actor-system filter fragments. */
struct filter_result {
    qmajik_effect_record far *node;
    int mark;
};

#endif
