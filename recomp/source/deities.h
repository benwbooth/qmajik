#ifndef QMAJIK_DEITY_TYPES_H
#define QMAJIK_DEITY_TYPES_H

/* One entry in the nine-deity table shared by prayer and world events. */
typedef struct qmajik_deity {
    char far *name;
    int favor;
} qmajik_deity;

extern char event_actor_message[];
extern char event_happens_message[];
extern char event_first_warning[];
extern char event_first_detail[];
extern char event_second_warning[];
extern char event_third_warning[];
extern char event_fourth_warning[];
extern char event_fifth_warning[];
extern char event_sixth_warning[];
extern char event_seventh_warning[];
extern char event_spawn_warning[];

#endif
