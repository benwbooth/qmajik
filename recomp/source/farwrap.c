#include "gstate.h"
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
extern int cleardevice();
extern void closegraph(void);
extern void restorecrtmode(void);
#endif
#include <stdio.h>
#if defined(QMAJIK_SEGMENT) && QMAJIK_SEGMENT == 0x041d
extern int write_message_line();
#else
extern int write_message_line();
#endif
extern void exit(int status);
extern int play_sound_effect();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
#ifdef QMAJIK_NATIVE_DATA_C041
#define message_0163 ((char near *)QMAJIK_ND000_ADDRESS(355))
#else
char message_0163[] = "no memory";
#endif
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
char message_016c[] = "you are still stuck in the pit";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
char message_03a1[] = "you almost fall through a trap door!";
#else
extern char message_03a1[];
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
void reset_and_select_mode_one(void)
{
    cleardevice();
    closegraph();
    restorecrtmode();
    printf(message_0163);
    exit(1);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int select_mode_six_and_show_text(void)
{
    play_sound_effect(6);
    write_message_line(message_03a1);
    return 1;
}
#endif
#endif

#ifndef QMAJIK_CURRENT_ACTION_RECORD_DECLARED
#define QMAJIK_CURRENT_ACTION_RECORD_DECLARED
struct current_action_record {
    char unused[0x35];
};
#endif

#if (!defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c) && \
    (!defined(QMAJIK_PART) || QMAJIK_PART == 2)
#define current_action \
    (*(struct current_action_record far * near *)(QMAJIK_GAME_DATA_BASE + 309U))
extern int spawn_timed_context_effect();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int apply_current_action_pair(int unused_1, int unused_2,
                              int first, int second)
{
    spawn_timed_context_effect(current_action, first, second);
    return 1;
}
#endif
#endif

extern int apply_light();
extern int detach_and_free_object_run();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
int apply_two_operations(void far *first, void far *second)
{
    apply_light(first, second);
    detach_and_free_object_run(first, second);
    return 0;
}
#endif

#ifndef QMAJIK_ACCUMULATED_RECORD_DECLARED
#define QMAJIK_ACCUMULATED_RECORD_DECLARED
struct accumulated_record {
    char unused[0x24];
    int value;
};
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
int accumulate_record_value(struct accumulated_record far *record)
{
    write_message_line(message_016c);
    record->value += actor_minimum_value(record);
    return 1;
}
#endif
