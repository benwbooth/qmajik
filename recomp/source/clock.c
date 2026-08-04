#include "gstate.h"
/* Calendar-clock cascade recovered from MAJIK.EXE. */

#ifndef QMAJIK_CLOCK_DECLARATIONS
#define QMAJIK_CLOCK_DECLARATIONS

struct shared_calendar_state_record {
    char unused_0000[0x62];
    int ticks;
    int hour;
    int lunar_day;
    int season_step;
    int year;
};

#define shared_calendar_state \
    (*(struct shared_calendar_state_record near *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line(char far *text);
extern int transform_random_actors(void);
extern int wake_matching_actors(void);
extern int put_matching_actors_to_sleep(void);

struct tell_time_state_record {
    char unused_0000[0x62];
    int minute_ticks;
    int hour;
    int day;
    int month;
    int year;
    char unused_006c[0xc9];
    void far *context_actor;
    char unused_0139[10];
    void far *focus_actor;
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

int object_tell_time_effect(void)
{
    if (tell_time_state.context_actor == tell_time_state.focus_actor) {
        write_message_line(tell_time_intro);
        sprintf(tell_time_buffer, tell_time_format,
                tell_time_state.hour, tell_time_state.minute_ticks / 20,
                tell_time_state.month + 1, tell_time_state.day + 1,
                tell_time_state.year);
        write_message_line(tell_time_buffer);
        play_sound_effect(6);
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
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
            ++shared_calendar_state.lunar_day;
            if (shared_calendar_state.lunar_day == 31)
                write_message_line(new_moon_message);
            else if (shared_calendar_state.lunar_day == 15) {
                write_message_line(full_moon_message);
                transform_random_actors();
            }
            if (shared_calendar_state.lunar_day > 30) {
                shared_calendar_state.lunar_day = 0;
                ++shared_calendar_state.season_step;
                if (shared_calendar_state.season_step > 12) {
                    shared_calendar_state.season_step = 0;
                    ++shared_calendar_state.year;
                }
                if (shared_calendar_state.season_step == 0)
                    write_message_line(winter_message);
                else if (shared_calendar_state.season_step == 3)
                    write_message_line(spring_message);
                else if (shared_calendar_state.season_step == 6)
                    write_message_line(summer_message);
                else if (shared_calendar_state.season_step == 9)
                    write_message_line(autumn_message);
            }
        }
    }
    return 0;
}
#endif
