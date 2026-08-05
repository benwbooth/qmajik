#include "qapi.h"
#include "gstate.h"
/* Stun-recovery tick recovered from MAJIK.EXE. */

#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int place_current_linked_target();
#endif
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

static char still_stunned_message[] = "you are still stunned!";
static char player_revives_message[] = "you revive!";
static char actor_revives_message[] = "it revives!";

/* One tick while stunned: a roll over the third base stat (adjusted by
   tag-0x461 effects through total_actor_effect) retargets the victim
   (place_current_linked_target); a bearer of the revival effect then has
   a chance to revive -- announced to whoever can see it -- removing this
   effect.  Any spellcast drops back to mode 1, a stunned hero has the
   view edges refreshed, and the tick's pace lands in the stored moves.
   Always answers 1: the turn is spent. */
int update_actor_revival(qmajik_actor far *actor, void far *effect)
{
    if (shared_game_state.hero == actor)
        write_message_line(still_stunned_message);

    if (random_below(100) >
        total_actor_effect(actor, QMAJIK_TAG_CONSTITUTION, actor->stats->base_stats[QMAJIK_STUN_RECOVERY_BASE_STAT_INDEX]))
        place_current_linked_target(actor);

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_REVIVAL) != 0 &&
        random_below(10) < 6) {
        if (shared_game_state.hero == actor)
            write_message_line(player_revives_message);
        else if (find_visible_actor(shared_game_state.hero->row,
                                    shared_game_state.hero->column,
                                    actor->row, actor->column) != 0)
            write_message_line(actor_revives_message);
        detach_and_free_effect(actor, effect);
    }

    if ((actor->state_flags & 4) != 0)
        set_record_state(actor, 1);
    if (shared_game_state.hero == actor)
        refresh_actor_view_edges(actor);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
