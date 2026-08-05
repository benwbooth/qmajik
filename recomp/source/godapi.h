#ifndef QMAJIK_GODAPI_H
#define QMAJIK_GODAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for deities, events, and time. */
int advance_calendar_clock();
int ensure_level_events(void);
int object_tell_time_effect();
int pray_or_sacrifice(qmajik_actor far *actor);
int put_matching_actors_to_sleep(void);
int transform_random_actors(void);
int update_deity_prayer();
int wake_matching_actors(void);

#endif
