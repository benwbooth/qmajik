#include "gstate.h"
/* Targeted actor interaction and follow-up recovered from MAJIK.EXE. */

struct interaction_record {
    struct interaction_record far *next;
};

struct interaction_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[4];
    struct interaction_actor far *target;
    char unused_14[0x10];
    int action_progress;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct interaction_shared_state {
    char unused_0000[0x143];
    struct interaction_actor far *current_actor;
};

#define interaction_shared \
    (*(struct interaction_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far * find_record_by_key_8();
extern int random_below();
extern int object_attempt_step();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern char far * describe_related_owner();
extern int remove_actor_effect_chain();
extern int resolve_actor_attack();
extern int play_sound_effect();
extern int melee_apply_hit_damage();
extern int compute_actor_link_tier();
extern int actor_minimum_value();

#ifndef interaction_message_buffer
extern char far shared_message_buffer[];
#define interaction_message_buffer shared_message_buffer
#endif
#ifndef interaction_prefix
char interaction_prefix[] = "the ";
#endif
char interaction_first_suffix[] = " takes a swing at";
char interaction_current_suffix[] = " you!";
char interaction_other_prefix[] = " the ";
char interaction_second_suffix[] = " hits";

int process_target_interaction(struct interaction_actor far *actor,
                               struct interaction_record far *record)
{
    struct interaction_actor far *target;
    register int direction;

    if (find_record_by_key_8(actor->records, 0x89) != 0) {
        do {
        } while ((direction = random_below(9)) == 5);
        direction = object_attempt_step(actor, direction);
        return direction;
    }

    target = actor->target;
    if (target == 0)
        return 0;

    if (find_visible_actor(
            interaction_shared.current_actor->row,
            interaction_shared.current_actor->column,
            actor->row, actor->column) != 0) {
        strcpy(interaction_message_buffer,
                                  interaction_prefix);
        strcat(interaction_message_buffer,
                                   describe_related_owner(actor));
        strcat(interaction_message_buffer,
                                   interaction_first_suffix);
        if (actor->target == interaction_shared.current_actor) {
            strcat(interaction_message_buffer,
                                       interaction_current_suffix);
        } else {
            strcat(interaction_message_buffer,
                                       interaction_other_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(target));
        }
        write_message_line(interaction_message_buffer);
    }

    if ((record = find_record_by_key_8(target->records, 0x1a)) != 0)
        remove_actor_effect_chain(target, record);

    if (resolve_actor_attack(actor, target) != 0) {
        play_sound_effect(1);
        if (find_visible_actor(
                interaction_shared.current_actor->row,
                interaction_shared.current_actor->column,
                actor->row, actor->column) != 0) {
            strcpy(interaction_message_buffer,
                                      interaction_prefix);
            strcat(interaction_message_buffer,
                                       describe_related_owner(actor));
            strcat(interaction_message_buffer,
                                       interaction_second_suffix);
            if (actor->target == interaction_shared.current_actor) {
                strcat(interaction_message_buffer,
                                           interaction_current_suffix);
            } else {
                strcat(interaction_message_buffer,
                                           interaction_other_prefix);
                strcat(interaction_message_buffer,
                                           describe_related_owner(target));
            }
            write_message_line(interaction_message_buffer);
        }
        melee_apply_hit_damage(actor, target);
    }

    direction = compute_actor_link_tier(actor);
    actor->action_progress +=
        actor_minimum_value(actor) / direction + 1;
    return 1;
}
