#include "gstate.h"
/* Small action and selection routines recovered from MAJIK.EXE. */

extern int play_sound_effect();
extern int write_message_line();

struct compact_position {
    char unused[0x0d];
    unsigned char row;
    unsigned char column;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1721
extern int place_map_object();
#endif
extern int visit_chained_owner_actions(void far *owner, int wanted_kind);

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1721
int apply_mode_four_action(void far *owner,
                           struct compact_position far *position)
{
    play_sound_effect(4);
    place_map_object(position->row, position->column, owner);
    visit_chained_owner_actions(owner, 0x419);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
char message_0034[] = "it welds itself on, you are cursed!";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
char message_0233[] = "you are still stuck in the web";
#endif

#define selected_record \
    (*(void far * volatile far *)(QMAJIK_GAME_DATA_BASE + 309U))
#define active_record \
    (*(void far * volatile far *)(QMAJIK_GAME_DATA_BASE + 323U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
int show_if_selected_record(void)
{
    play_sound_effect(0x13);
    if (selected_record == active_record)
        write_message_line(message_0034);
    return 0;
}
#endif

struct accumulated_value {
    char unused[0x24];
    int value;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
int update_active_record_value(struct accumulated_value far *record)
{
    if (active_record == record)
        write_message_line(message_0233);
    record->value += actor_minimum_value(record);
    return 1;
}
#endif

extern int random_below();
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2844
int choose_random_action(int first, int second)
{
    register int action;

    if (random_below(10) < 6)
        return 0;
    do {
    } while ((action = random_below(9)) == 5);
    return try_actor_direction_fallbacks(first, second, action);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
#ifndef QMAJIK_NATIVE_DATA_STAT
char message_04d7[] = "you feel protected";
#endif

struct selected_actor_record {
    char unused[0x2f];
    unsigned char level;
};

struct threshold_value_record {
    char unused[0x12];
    int value;
};

#define selected_actor \
    (*(struct selected_actor_record far * far *) \
      (QMAJIK_GAME_DATA_BASE + 309U))

int add_high_level_value(void far *candidate,
                         struct threshold_value_record far *record,
                         int value)
{
    if (selected_actor->level >= 6) {
        if (active_record == candidate)
            write_message_line(message_04d7);
        return record->value + value;
    }
    return value;
}

int add_low_level_value(void far *candidate,
                        struct threshold_value_record far *record,
                        int value)
{
    if (selected_actor->level <= 3) {
        if (active_record == candidate)
            write_message_line(message_04d7);
        return record->value + value;
    }
    return value;
}
#endif

#undef active_record
#undef selected_record
