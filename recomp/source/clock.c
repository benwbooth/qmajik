#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Calendar-clock cascade recovered from MAJIK.EXE. */

#ifndef QMAJIK_CLOCK_DECLARATIONS
#define QMAJIK_CLOCK_DECLARATIONS

enum calendar_rule {
    CALENDAR_TICKS_PER_MINUTE = 20,
    CALENDAR_HOUR_TICK_LIMIT = 1200,
    CALENDAR_NIGHT_HOUR = 19,
    CALENDAR_MORNING_HOUR = 7,
    CALENDAR_HOUR_LIMIT = 24,
    CALENDAR_NEW_MOON_DAY = 31,
    CALENDAR_FULL_MOON_DAY = 15,
    CALENDAR_DAY_LIMIT = 30,
    CALENDAR_MONTH_LIMIT = 12,
    CALENDAR_WINTER_MONTH = 0,
    CALENDAR_SPRING_MONTH = 3,
    CALENDAR_SUMMER_MONTH = 6,
    CALENDAR_AUTUMN_MONTH = 9,
    CALENDAR_DISPLAY_BASE = 1
};

/* Keep the original near-data access while sharing one canonical layout. */
#define calendar_state \
    (*(qmajik_game_state_record near *)QMAJIK_GAME_DATA_BASE)
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern int transform_random_actors(void);
#endif
#ifndef __clang__
extern int wake_matching_actors(void);
#endif
#ifndef __clang__
extern int put_matching_actors_to_sleep(void);
#endif

#define tell_time_state \
    (*(qmajik_game_state_record near *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define tell_time_buffer shared_message_buffer
#ifndef __clang__
extern void play_sound_effect(qmajik_sound_effect effect);
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
static char night_message[] = "it is night";
static char morning_message[] = "good morning";
static char new_moon_message[] = "it is a new moon";
static char full_moon_message[] = "it is full moon";
static char winter_message[] = "it is Winter. Happy New Year!";
static char spring_message[] = "it is Spring";
static char summer_message[] = "it is Summer";
static char autumn_message[] = "it is Autumn";
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
static char tell_time_intro[] = "at the tone, the time and date is:";
static char tell_time_format[] = "%d:%d %d-%d-%d";

/* The tell-time effect: when the acting creature is the hero, speak
   the time as hour:minute month-day-year with a tone (sound 6). */
int object_tell_time_effect(void)
{
    if (tell_time_state.focus_actor == tell_time_state.hero) {
        write_message_line(tell_time_intro);
        sprintf(tell_time_buffer, tell_time_format,
                tell_time_state.calendar_hour,
                tell_time_state.calendar_ticks / CALENDAR_TICKS_PER_MINUTE,
                tell_time_state.calendar_month + CALENDAR_DISPLAY_BASE,
                tell_time_state.calendar_day + CALENDAR_DISPLAY_BASE,
                tell_time_state.calendar_year);
        write_message_line(tell_time_buffer);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* One calendar tick.  Nightfall at 19:00 wakes the nocturnal kind,
   morning at 7:00 puts it to sleep; day 15 is the full moon (with its
   transformation pass), day 31 the new moon; the seasons turn with
   the months and winter starts the new year. */
int advance_calendar_clock(void)
{
    ++calendar_state.calendar_ticks;
    if (calendar_state.calendar_ticks > CALENDAR_HOUR_TICK_LIMIT) {
        calendar_state.calendar_ticks = 0;
        ++calendar_state.calendar_hour;
        if (calendar_state.calendar_hour == CALENDAR_NIGHT_HOUR) {
            write_message_line(night_message);
            wake_matching_actors();
        }
        else if (calendar_state.calendar_hour == CALENDAR_MORNING_HOUR) {
            write_message_line(morning_message);
            put_matching_actors_to_sleep();
        }
        if (calendar_state.calendar_hour > CALENDAR_HOUR_LIMIT) {
            calendar_state.calendar_hour = 0;
            ++calendar_state.calendar_day;
            if (calendar_state.calendar_day == CALENDAR_NEW_MOON_DAY)
                write_message_line(new_moon_message);
            else if (calendar_state.calendar_day == CALENDAR_FULL_MOON_DAY) {
                write_message_line(full_moon_message);
                transform_random_actors();
            }
            if (calendar_state.calendar_day > CALENDAR_DAY_LIMIT) {
                calendar_state.calendar_day = 0;
                ++calendar_state.calendar_month;
                if (calendar_state.calendar_month > CALENDAR_MONTH_LIMIT) {
                    calendar_state.calendar_month = 0;
                    ++calendar_state.calendar_year;
                }
                if (calendar_state.calendar_month == CALENDAR_WINTER_MONTH)
                    write_message_line(winter_message);
                else if (calendar_state.calendar_month == CALENDAR_SPRING_MONTH)
                    write_message_line(spring_message);
                else if (calendar_state.calendar_month == CALENDAR_SUMMER_MONTH)
                    write_message_line(summer_message);
                else if (calendar_state.calendar_month == CALENDAR_AUTUMN_MONTH)
                    write_message_line(autumn_message);
            }
        }
    }
    return 0;
}
#endif
