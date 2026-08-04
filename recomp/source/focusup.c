#include "gstate.h"
/* Focused-actor update recovered from MAJIK.EXE. */

struct update_record {
    char unused_00[0x12];
    int value;
};

struct actor_record {
    char unused_00[0x24];
    int accumulated_value;
};

struct shared_actor_state {
    char unused_0000[0x135];
    struct actor_record far *focus;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state far *)QMAJIK_GAME_DATA_BASE)
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
extern void apply_update_values(int two, int minus_one, int value,
                                int minus_one2, int first, int second);
#endif
extern int actor_minimum_value();
extern int random_below(int limit);
extern int remove_actor_effect_chain();

int update_focused_actor(struct update_record far *record,
                         int first, int second)
{
    apply_update_values(2, -1, record->value, -1, first, second);
    if (shared_actor_state.focus != shared_actor_state.current_actor) {
        shared_actor_state.focus->accumulated_value +=
            actor_minimum_value(shared_actor_state.focus);
        if (random_below(0x14) < 5)
            remove_actor_effect_chain(shared_actor_state.focus, record);
    }
    return 1;
}
