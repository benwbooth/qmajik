#ifndef QMAJIK_GODAPI_H
#define QMAJIK_GODAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for deities, events, and time. */
int advance_calendar_clock(int unused_game_clock);
int deity_favor_tick();
int ensure_level_events QMAJIK_CALL_PARAMS((void));
int object_tell_time_effect();
int pray_or_sacrifice QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int put_matching_actors_to_sleep QMAJIK_CALL_PARAMS((void));
int transform_random_actors QMAJIK_CALL_PARAMS((void));
int update_deity_prayer();
int wake_matching_actors QMAJIK_CALL_PARAMS((void));

#endif
