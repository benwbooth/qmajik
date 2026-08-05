#include "qapi.h"
#include "gstate.h"
/* Noxious-gas exposure tick recovered from MAJIK.EXE. */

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
extern char far * describe_related_owner();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif

#ifndef gas_message_prefix
char gas_message_prefix[] = "the ";
#endif
char player_choke_message[] = "the stink makes you choke";
char player_fumes_message[] = "you are surrounded by noxious fumes";
char actor_choke_suffix[] = " is gasping and choking";

/* One tick inside noxious gas: usually a third of the effect's magnitude
   comes off the victim's hit points; the hero chokes aloud, and a monster
   the hero can see (find_visible_actor tests the line of sight) is named
   "gasping and choking".  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int apply_noxious_gas(qmajik_actor far *actor,
                      qmajik_pool_record far *effect)
{
    register int damage;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        goto return_one;
    if (effect->flags == QMAJIK_RECORD_FREED)
        goto return_one;
    if (!(random_below(4) - 1))
        goto return_zero;

    damage = effect->magnitude;
    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);
        if (random_below(10) < 6)
            write_message_line(player_choke_message);
        else
            write_message_line(player_fumes_message);
    } else if (random_below(10) < 6 &&
               find_visible_actor(
                   shared_game_state.hero->row,
                   shared_game_state.hero->column,
                   actor->row, actor->column) != 0L) {
        strcpy(message_buffer, gas_message_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_choke_suffix);
        write_message_line(message_buffer);
    } else
        goto apply_damage;
    play_sound_effect(QMAJIK_SOUND_PULSES_THREE);

apply_damage:
    damage = damage < 0 ? 0 : damage / 3;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points >= 0)
        goto return_zero;
    destroy_actor(actor);

return_one:
    return 1;
return_zero:
    return 0;
}
