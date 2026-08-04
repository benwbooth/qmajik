#include "gstate.h"
/* Actor theft resolution recovered from MAJIK.EXE. */

struct theft_statistics {
    char unused_00[7];
    unsigned char perception;
};

struct theft_actor {
    char unused_00[0x14];
    struct theft_statistics far *statistics;
    void far *stealable_item;
    char unused_1c[8];
    int progress;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct theft_shared_state {
    char unused_0000[0x135];
    struct theft_actor far *thief;
    char unused_0139[0x0a];
    struct theft_actor far *focus_actor;
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define theft_shared \
    (*(struct theft_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* This call ABI carries the shared DGROUP buffer as a near offset. */
extern char far shared_message_buffer[];
#define theft_message_buffer shared_message_buffer
#else
extern struct theft_shared_state theft_shared;
extern char far theft_message_buffer[];
#endif
extern int random_below(int upper);
extern int resolve_actor_attack();
extern char far *format_item_display_name();
extern void detach_actor_from_cell();
extern void place_cell_payload();

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define theft_actor_prefix ((char near *)293)
#else
char theft_message_buffer[157];
#endif
char theft_tug_message[] = "you feel a tug on your pack!";
char theft_attempt_message[] = "you attempt to steal!";
char theft_success_prefix[] = "you steal a";
#ifndef QMAJIK_C284_TRANSLATION_UNIT
char theft_actor_prefix[] = "the ";
#endif
char theft_disappears_suffix[] = " disappears!!!";

int resolve_actor_theft(struct theft_actor far *victim)
{
    void far *item;

    if (random_below(100) <
        total_actor_effect(victim, 0x41e,
                           victim->statistics->perception)) {
        if (theft_shared.focus_actor == victim)
            write_message_line(theft_tug_message);
        else if (theft_shared.thief == theft_shared.focus_actor)
            write_message_line(theft_attempt_message);
    }

    if (resolve_actor_attack(theft_shared.thief, victim) != 0) {
        if ((item = victim->stealable_item) != 0) {
            unlink_actor_node(victim, item);
            insert_inventory_chain(theft_shared.thief, item);

            if (theft_shared.thief == theft_shared.focus_actor) {
                strcpy(theft_message_buffer, theft_success_prefix);
                strcat(theft_message_buffer,
                       format_item_display_name(item));
                write_message_line(theft_message_buffer);
            }

            if (path_reaches_coordinate(victim,
                                        theft_shared.thief->row,
                                        theft_shared.thief->column) != 0 &&
                theft_shared.focus_actor == victim) {
                play_sound_effect(13);
                strcpy(theft_message_buffer,
                       (char far *)theft_actor_prefix);
                strcat(theft_message_buffer,
                       describe_related_owner(theft_shared.thief));
                strcat(theft_message_buffer,
                       theft_disappears_suffix);
                write_message_line(theft_message_buffer);
            }

            if (theft_shared.thief != theft_shared.focus_actor) {
                detach_actor_from_cell(theft_shared.thief);
                place_cell_payload(0, 0, theft_shared.thief);
            }
        }
    }

    theft_shared.thief->progress +=
        actor_minimum_value(theft_shared.thief);
    return 1;
}

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef theft_message_buffer
#undef theft_shared
#endif
