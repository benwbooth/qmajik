#ifndef QMAJIK_GODCALL_H
#define QMAJIK_GODCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the deities, events, and time Turbo C translation unit. */
int advance_calendar_clock(int unused_game_clock);
qmajik_actor far *create_creature(int kind_index, int variant, int form, int level);
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int deity_favor_tick();
char far * describe_related_owner();
int detach_and_free_effect();
int drop_hoard();
int ensure_level_events QMAJIK_CALL_PARAMS((void));
int execute_cell_position_callbacks();
int find_open_position();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
qmajik_actor far * find_visible_actor();
int free_record_chain();
void far * make_record();
void far * notify_matching_items();
int object_tell_time_effect();
int pace_after_effects();
int place_cell_payload(int row, int column, void far *payload);
int place_on_map();
int play_sound_effect();
int pray_or_sacrifice QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_effect_record far * prepend_effect_record();
int put_matching_actors_to_sleep QMAJIK_CALL_PARAMS((void));
int random_below();
unsigned read_key_code();
int refresh_creature_panel();
void far * remove_actor_record();
int resolve_strike_damage();
int run_tag_items();
int set_record_state();
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcat(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcat(char far *destination, const char far *source);
#endif
#endif
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcpy(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcpy(char far *destination, const char far *source);
#endif
#endif
int transform_random_actors QMAJIK_CALL_PARAMS((void));
int unlink_actor_node();
int update_deity_prayer();
int wake_matching_actors QMAJIK_CALL_PARAMS((void));
int write_message_line(char far *text);
long clock();
void sound();
int sprintf(char far *destination, const char far *format, ...);

#endif
