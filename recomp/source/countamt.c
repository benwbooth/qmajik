#include "qapi.h"
#include "actors.h"
/* Kind-matched effect total over creature and equipment recovered from MAJIK.EXE. */

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#else
#ifndef __clang__
extern void far * find_record_by_kind();
#endif
#endif

/* Sum the magnitudes of every kind-matched effect on the creature itself
   and on everything chained in its sixteen equipment slots, capped at 100.
   The damage handlers read the answer as a resistance percentage. */
int count_effect_amount(qmajik_actor far *actor, int kind)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    qmajik_pool_record far *effect;
    int index;
    register int total;
    register int wanted_kind;

    wanted_kind = kind;
    total = 0;
    effect = find_record_by_kind(actor->effects, wanted_kind);
    while (effect != 0) {
        total += effect->magnitude;
        effect = effect->next;
        effect = find_record_by_kind(effect, wanted_kind);
    }

    if (actor->equipment_slots != 0) {
        slot = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            item = *slot;
            while (item != 0) {
                effect = find_record_by_kind(item->effects, wanted_kind);
                while (effect != 0) {
                    total += effect->magnitude;
                    effect = effect->next;
                    effect = find_record_by_kind(effect, wanted_kind);
                }
                item = item->next;
            }
            ++slot;
        }
    }
    total = total > QMAJIK_PERCENT_ROLL_FACES ?
        QMAJIK_PERCENT_ROLL_FACES : total;
    return total;
}
