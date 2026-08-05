#include "qapi.h"
#include "gstate.h"
/* Flight-collision damage against an obstacle recovered from MAJIK.EXE. */

#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void far * destroy_actor();
#endif
#else
#ifndef __clang__
extern void far * destroy_actor();
#endif
#endif
#ifndef __clang__
extern int draw_hit_points();
#endif

/* Something in flight slams into an obstacle: the obstacle's kind-0x405
   action list runs, and the flier loses shield*momentum/1000 hit points
   (the shield byte reading as heft, the momentum from its flight
   flight effect).  Death destroys it; the hero's hits line is redrawn. */
int apply_position_damage(qmajik_actor far *actor,
                          void far *obstacle)
{
    qmajik_pool_record far *effect;

    play_sound_effect(QMAJIK_SOUND_CRACKLE_SHORT);
    run_tag_items(obstacle, QMAJIK_TAG_TOUCH_PRIMARY);
    if ((effect = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_ITEM_FLIGHT)) != 0) {
        actor->stats->hit_points -=
            (int)((unsigned int)actor->shield * effect->magnitude) / 1000;
    }
    if (actor->stats->hit_points < 0)
        destroy_actor(actor);
    if (shared_game_state.hero == actor)
        draw_hit_points(actor);
    return 0;
}
