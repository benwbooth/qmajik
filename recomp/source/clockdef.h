#ifndef QMAJIK_CALENDAR_CLOCK_INTERNALS_H
#define QMAJIK_CALENDAR_CLOCK_INTERNALS_H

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
#define tell_time_state \
    (*(qmajik_game_state_record near *)QMAJIK_GAME_DATA_BASE)

extern char far shared_message_buffer[];
#define tell_time_buffer shared_message_buffer

#endif
