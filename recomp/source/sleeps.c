#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Nightfall/morning sleep transition pass recovered from MAJIK.EXE. */

enum sleep_transition_rule {
    SLEEP_TRANSITION_ACTOR_KIND = 5
};
#ifndef __clang__
extern long find_visible_actor(int first_row, int first_column,
                               int second_row, int second_column);
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern void set_record_state();
#endif

static char opens_eyes_format[] = "the %s opens his eyes!";
static char falls_asleep_format[] = "the %s falls asleep!";

/* Nightfall: every sleeping kind-5 creature wakes, fixes its quarry
   on the hero and goes to mode 1 (hunting); announced when the hero
   can see it. */
int wake_matching_actors(void)
{
    qmajik_actor far *actor;

    actor = shared_game_state.creature_list;
    while (actor != 0) {
        if (actor->kind_index == SLEEP_TRANSITION_ACTOR_KIND) {
            if (shared_game_state.hero != actor) {
                if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
                    if (find_visible_actor(
                            shared_game_state.hero->row,
                            shared_game_state.hero->column,
                            actor->row, actor->column) != 0) {
                        sprintf(message_buffer, opens_eyes_format,
                                describe_related_owner(actor));
                        write_message_line(message_buffer);
                    }
                    actor->quarry = shared_game_state.hero;
                    set_record_state(actor, QMAJIK_CREATURE_HUNTING);
                }
            }
        }
        actor = actor->next;
    }
    return 0;
}

/* Morning: every kind-5 creature drops its quarry and goes to mode 2
   (asleep); announced when the hero can see it. */
int put_matching_actors_to_sleep(void)
{
    qmajik_actor far *actor;

    actor = shared_game_state.creature_list;
    while (actor != 0) {
        if (actor->kind_index == SLEEP_TRANSITION_ACTOR_KIND) {
            if (shared_game_state.hero != actor) {
                if (find_visible_actor(
                        shared_game_state.hero->row,
                        shared_game_state.hero->column,
                        actor->row, actor->column) != 0) {
                    sprintf(message_buffer, falls_asleep_format,
                            describe_related_owner(actor));
                    write_message_line(message_buffer);
                }
                actor->quarry = 0;
                set_record_state(actor, QMAJIK_CREATURE_ASLEEP);
            }
        }
        actor = actor->next;
    }
    return 0;
}
