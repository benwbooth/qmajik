#ifndef QMAJIK_DEITY_DATA_H
#define QMAJIK_DEITY_DATA_H

#include "deities.h"

/* One owner for deity favor, world control, moods, and prayer text. */
extern qmajik_deity shared_deity_events[];
extern int shared_deity_selection;
extern char far *shared_deity_moods[];

extern char prayer_odin_name[];
extern char prayer_zeus_name[];
extern char prayer_freya_name[];
extern char prayer_crom_name[];
extern char prayer_gaia_name[];
extern char prayer_frigga_name[];
extern char prayer_apollo_name[];
extern char prayer_mars_name[];
extern char prayer_loki_name[];

extern char mood_angry[];
extern char mood_irate[];
extern char mood_concerned[];
extern char mood_noncommittal[];
extern char mood_pleased[];
extern char mood_exalted[];

extern char prayer_prefix[];
extern char control_suffix[];
extern char favor_join[];
extern char sacrifice_prefix[];
extern char sacrifice_prompt_suffix[];
extern char sacrifice_cursed[];
extern char sacrifice_vanished[];
extern char sacrifice_low_value[];
extern char deity_message_prefix[];
extern char deity_message_suffix[];

extern char event_first_warning[];
extern char event_first_detail[];
extern char event_actor_message[];
extern char event_happens_message[];
extern char event_second_warning[];
extern char event_third_warning[];
extern char event_fourth_warning[];
extern char event_fifth_warning[];
extern char event_sixth_warning[];
extern char event_seventh_warning[];
extern char event_spawn_warning[];

#endif
