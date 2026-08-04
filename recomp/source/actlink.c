#include "gstate.h"
/* Current-actor linked-target placement recovered from MAJIK.EXE. */

struct linked_target {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct target_links {
    struct linked_target far *primary;
    struct linked_target far *secondary;
    struct linked_target far *tertiary;
};

struct actor_record {
    char unused_00[0x1c];
    struct target_links far *targets;
    char unused_20[0x0b];
    unsigned char row;
    unsigned char column;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#ifndef QMAJIK_NAV_TRANSLATION_UNIT
#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
#endif
extern int visit_chained_owner_actions();
extern int add_object_chain_to_cell();

struct behavior_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[4];
    void far *detect_target;
};

extern int move_toward_linked_actor();

#ifndef QMAJIK_OMIT_CONFUSED_WANDER
int confused_wander_or_pursue_tick(struct behavior_actor far *actor,
                                   void far *record)
{
    if (find_record_by_key_8(actor->records, 0x89) != 0)
        return choose_random_action(actor, record);

    if (actor->detect_target != 0) {
        record = create_at_head_8(actor, 0x1a, 0, 0, 0x414, 0xa6);
        move_toward_linked_actor(actor, record);
        return 1;
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_LINKED_TARGET
int place_current_linked_target(struct actor_record far *actor)
{
    struct linked_target far *target;

    if (shared_actor_state.current_actor == actor) {
        target = actor->targets->primary;
        if (target != 0) {
            if (visit_chained_owner_actions(target, 0x3eb) == 0) {
                actor->targets->primary = 0;
                if (actor->targets->secondary == target)
                    actor->targets->secondary = 0;
            } else {
                target = 0;
            }
        }
        if (target == 0) {
            target = actor->targets->secondary;
            if (visit_chained_owner_actions(target, 0x3eb) != 0)
                return 0;
            if (actor->targets->secondary == actor->targets->tertiary) {
                if (visit_chained_owner_actions(target, 0x3ea) != 0)
                    return 0;
                actor->targets->tertiary = 0;
            }
            actor->targets->secondary = 0;
        }
        if (target != 0) {
            target->row = actor->row;
            target->column = actor->column;
            visit_chained_owner_actions(target, 0x3ee);
            add_object_chain_to_cell(actor->row, actor->column, target);
        }
    }
    return 0;
}
#endif
