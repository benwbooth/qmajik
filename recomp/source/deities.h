#ifndef QMAJIK_DEITY_TYPES_H
#define QMAJIK_DEITY_TYPES_H

/* One entry in the nine-deity table shared by prayer and world events. */
typedef struct qmajik_deity {
    char far *name;
    int favor;
} qmajik_deity;

#endif
