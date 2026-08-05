#include "qapi.h"
#include "gstate.h"
/* Smoke-exposure tick recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far * describe_related_owner();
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

static char player_smoke_message[] = "the smoke makes you cough";
static char actor_prefix[] = "the ";
static char actor_smoke_suffix[] = " is enveloped in smoke";

/* One tick inside smoke: usually a quarter of the effect's magnitude
   comes off the victim's hit points; the hero coughs aloud, and a monster
   the hero can see (find_visible_actor tests the line of sight) is named
   "enveloped in smoke".  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int update_actor_smoke_damage(qmajik_actor far *actor,
                              qmajik_pool_record far *effect)
{
    register int damage;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (effect->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(QMAJIK_SMOKE_DAMAGE_ROLL_FACES) -
            QMAJIK_RANDOM_RESULT_BASE == 0)
        goto survived;

    damage = effect->magnitude;
    play_sound_effect(QMAJIK_SOUND_PULSES_THREE);
    if (shared_game_state.hero == actor) {
        if (random_below(QMAJIK_SMOKE_MESSAGE_ROLL_FACES) <
            QMAJIK_SMOKE_MESSAGE_ROLL_UNDER)
            write_message_line(player_smoke_message);
    } else if (random_below(QMAJIK_SMOKE_MESSAGE_ROLL_FACES) <
                   QMAJIK_SMOKE_MESSAGE_ROLL_UNDER &&
               find_visible_actor(shared_game_state.hero->row,
                                   shared_game_state.hero->column,
                                   actor->row, actor->column) != 0) {
        strcpy(message_buffer, actor_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_smoke_suffix);
        write_message_line(message_buffer);
    }

    damage = damage < 0 ? 0 : damage / QMAJIK_SMOKE_DAMAGE_DIVISOR;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points >= 0)
        goto survived;
    destroy_actor(actor);
    return 1;

survived:
    return 0;
}
