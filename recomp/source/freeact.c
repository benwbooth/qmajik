#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Actor release and residual-effect cleanup recovered from MAJIK.EXE. */

#ifndef __clang__
extern int detach_and_free_effect();
#endif

static char freed_message[] = "it is freed";

/* Free a bound (tamed) creature that still exists: clear its owner and
   quarry, strip its standing order, follower duration, and follower bond,
   and mark its square changed. Skipped when the triggering record was
   already released. */
int release_bound_actor(qmajik_actor far *actor,
                        qmajik_pool_record far *effect)
{
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        actor->leader != 0 &&
        (effect == 0 || effect->flags != QMAJIK_RECORD_FREED)) {
        set_record_state(actor, QMAJIK_STATE_START_HUNTING);
        actor->leader = 0;
        actor->quarry = 0;
        write_message_line(freed_message);

        effect = (qmajik_pool_record far *)find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_TAMED_ORDER);
        if (effect != 0)
            detach_and_free_effect(actor, effect);

        effect = (qmajik_pool_record far *)find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_FOLLOWER_DURATION);
        if (effect != 0) {
remove_residual_effect:
            detach_and_free_effect(actor, effect);
        }
        effect = (qmajik_pool_record far *)find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_FOLLOWER_BOND);
        if (effect != 0)
            goto remove_residual_effect;
        shared_game_state.screen_cells[actor->row][actor->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 1;
}
