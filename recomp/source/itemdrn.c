#include "qapi.h"
#include "gstate.h"
/* Holy/unholy aura vitality drain recovered from MAJIK.EXE. */

enum qmajik_aura_drain_rule {
    QMAJIK_HOLY_AURA_SELECTOR = 62,
    QMAJIK_HOLY_AURA_EFFECT = 125,
    QMAJIK_UNHOLY_AURA_EFFECT = 164,
    QMAJIK_AURA_DRAIN_DIVISOR = 6,
    QMAJIK_AURA_DRAIN_BONUS = 1
};

extern char far shared_message_buffer[];
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#ifndef __clang__
extern int strcat();
#endif

char item_drain_prefix[] = "the monster screams in rage at the ";
char item_drain_first[] = "holyness";
char item_drain_second[] = "unholyness";
char item_drain_death[] = "it is banished!";

/* Drain a creature bearing the selected holy or unholy aura effect. It loses
   a sixth of
   its hit points plus one and is banished below zero; the scream is
   reported only when the hero is the acting creature. */
int drain_aura_bearer(qmajik_actor far *actor,
                      qmajik_effect_record far *effect)
{
    register int aura_kind;

    if (effect->kind == QMAJIK_HOLY_AURA_SELECTOR)
        aura_kind = QMAJIK_HOLY_AURA_EFFECT;
    else
        aura_kind = QMAJIK_UNHOLY_AURA_EFFECT;

    if (find_record_by_kind(actor->effects, aura_kind) != 0) {
        if (shared_game_state.focus_actor == shared_game_state.hero) {
            sprintf(shared_message_buffer, item_drain_prefix);
            if (aura_kind == QMAJIK_HOLY_AURA_EFFECT)
                strcat(shared_message_buffer, item_drain_first);
            else
                strcat(shared_message_buffer, item_drain_second);
            write_message_line(shared_message_buffer);
        }
        actor->stats->hit_points -=
            actor->stats->hit_points / QMAJIK_AURA_DRAIN_DIVISOR +
            QMAJIK_AURA_DRAIN_BONUS;
        if (actor->stats->hit_points < 0) {
            write_message_line(item_drain_death);
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
