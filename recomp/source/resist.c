#include "qapi.h"
#include "gstate.h"
/* Accumulated effect-resistance check recovered from MAJIK.EXE. */

#ifndef __clang__
extern qmajik_effect_record far *find_record_by_tag(
    qmajik_effect_record far *record, int kind);
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif

/* Roll d100 against the actor's spell resistance: the sum of every
   effect tagged 0x412 (protection) or 0x40e, plus its 0x41b effect
   total scaled by the fourth base stat.  find_record_by_tag searches
   the tag word at +0x0e.  Returns nonzero when the actor resists. */
int effect_resistance_succeeds(qmajik_actor far *actor)
{
    qmajik_effect_record far *effect;
    register int resistance;

    resistance = 0;
    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_tag(effect, QMAJIK_TAG_EFFECT_PROTECTION);
        if (effect != 0)
            resistance += effect->magnitude;
        if (effect != 0)
            effect = effect->next;
    }

    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_tag(effect, QMAJIK_TAG_TOUCH_RESISTANCE);
        if (effect != 0)
            resistance += effect->magnitude;
        if (effect != 0)
            effect = effect->next;
    }

    return random_below(QMAJIK_PERCENT_ROLL_FACES) <
           total_actor_effect(actor, QMAJIK_EFFECT_RESISTANCE_STAT,
                           actor->stats->base_stats[
                               QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) +
               resistance;
}
