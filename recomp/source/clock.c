#include "gstate.h"
/* Calendar-clock cascade recovered from MAJIK.EXE. */

#ifndef QMAJIK_CLOCK_DECLARATIONS
#define QMAJIK_CLOCK_DECLARATIONS

/*
 * Calendar words at DGROUP+0x62: twenty ticks make a minute, 1200 a
 * one-hour carry, 24 hours a day, 30 days a month, 12 months a year.
 */
struct shared_calendar_state_record {
    char before_ticks[0x62];            /* the game-state block head — unread here */
    int ticks;                          /* +0x62 ticks within the hour */
    int hour;                           /* +0x64 */
    int day;                            /* +0x66 day of the month; moon phase too */
    int month;                          /* +0x68 seasons turn at months 0/3/6/9 */
    int year;                           /* +0x6a */
};

#define shared_calendar_state \
    (*(struct shared_calendar_state_record near *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line(char far *text);
extern int transform_random_actors(void);
extern int wake_matching_actors(void);
extern int put_matching_actors_to_sleep(void);

/* The same calendar words plus the acting creature and the hero. */
struct tell_time_state_record {
    char before_ticks[0x62];            /* the game-state block head — unread here */
    int ticks;                          /* +0x62 ticks within the hour (20 per minute) */
    int hour;                           /* +0x64 */
    int day;                            /* +0x66 */
    int month;                          /* +0x68 */
    int year;                           /* +0x6a */
    char before_focus[0xc9];            /* +0x6c through the event queue — unread here */
    void far *focus;                    /* +0x135 the creature currently acting */
    char before_hero[10];               /* +0x139 message line, screen grid, creatures */
    void far *hero;                     /* +0x143 the hero pointer */
};

#define tell_time_state \
    (*(struct tell_time_state_record near *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define tell_time_buffer shared_message_buffer
extern int sprintf(char far *destination, char far *format, ...);
extern void play_sound_effect(int effect);

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
static char night_message[] = "it is night";
static char morning_message[] = "good morning";
static char new_moon_message[] = "it is a new moon";
static char full_moon_message[] = "it is full moon";
static char winter_message[] = "it is Winter. Happy New Year!";
static char spring_message[] = "it is Spring";
static char summer_message[] = "it is Summer";
static char autumn_message[] = "it is Autumn";
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
static char tell_time_intro[] = "at the tone, the time and date is:";
static char tell_time_format[] = "%d:%d %d-%d-%d";

/* The tell-time effect: when the acting creature is the hero, speak
   the time as hour:minute month-day-year with a tone (sound 6). */
int object_tell_time_effect(void)
{
    if (tell_time_state.focus == tell_time_state.hero) {
        write_message_line(tell_time_intro);
        sprintf(tell_time_buffer, tell_time_format,
                tell_time_state.hour, tell_time_state.ticks / 20,
                tell_time_state.month + 1, tell_time_state.day + 1,
                tell_time_state.year);
        write_message_line(tell_time_buffer);
        play_sound_effect(6);
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* One calendar tick.  Nightfall at 19:00 wakes the nocturnal kind,
   morning at 7:00 puts it to sleep; day 15 is the full moon (with its
   transformation pass), day 31 the new moon; the seasons turn with
   the months and winter starts the new year. */
int advance_calendar_clock(void)
{
    ++shared_calendar_state.ticks;
    if (shared_calendar_state.ticks > 1200) {
        shared_calendar_state.ticks = 0;
        ++shared_calendar_state.hour;
        if (shared_calendar_state.hour == 19) {
            write_message_line(night_message);
            wake_matching_actors();
        }
        else if (shared_calendar_state.hour == 7) {
            write_message_line(morning_message);
            put_matching_actors_to_sleep();
        }
        if (shared_calendar_state.hour > 24) {
            shared_calendar_state.hour = 0;
            ++shared_calendar_state.day;
            if (shared_calendar_state.day == 31)
                write_message_line(new_moon_message);
            else if (shared_calendar_state.day == 15) {
                write_message_line(full_moon_message);
                transform_random_actors();
            }
            if (shared_calendar_state.day > 30) {
                shared_calendar_state.day = 0;
                ++shared_calendar_state.month;
                if (shared_calendar_state.month > 12) {
                    shared_calendar_state.month = 0;
                    ++shared_calendar_state.year;
                }
                if (shared_calendar_state.month == 0)
                    write_message_line(winter_message);
                else if (shared_calendar_state.month == 3)
                    write_message_line(spring_message);
                else if (shared_calendar_state.month == 6)
                    write_message_line(summer_message);
                else if (shared_calendar_state.month == 9)
                    write_message_line(autumn_message);
            }
        }
    }
    return 0;
}
#endif
