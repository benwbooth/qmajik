#include "qapi.h"
/* Record and effect-chain equality test recovered from MAJIK.EXE. */

#include "items.h"

#ifndef __clang__
extern void far *find_record_by_kind();
#endif

/* Decide whether two items may NOT stack: 1 when they differ, 0 when
   they match. They must agree on appearance, class, variant, flag word,
   and kind, and every effect of the first (kind-10 quantities aside)
   must find a same-kind effect on the second agreeing in handler,
   flags, tag, and strength -- an enchantment (kind 4) must match its
   magnitude too. invadd.c calls this through inventory_items_match. */
int items_do_not_stack(qmajik_item far *candidate,
                       qmajik_item far *existing)
{
    qmajik_pool_record far *effect;
    qmajik_pool_record far *matching;

    if (candidate->appearance == existing->appearance &&
        candidate->item_class == existing->item_class &&
        candidate->variant == existing->variant &&
        candidate->flags == existing->flags &&
        candidate->kind == existing->kind) {
        effect = candidate->effects;
        while (effect != 0) {
            if (effect->kind != QMAJIK_EFFECT_QUANTITY) {
                matching = find_record_by_kind(existing->effects, effect->kind);
                if (matching == 0 ||
                    effect->handler != matching->handler ||
                    effect->flags != matching->flags ||
                    effect->tag != matching->tag ||
                    effect->strength != matching->strength ||
                    (effect->kind == QMAJIK_EFFECT_ENCHANTMENT &&
                     effect->magnitude != matching->magnitude))
                    return 1;
            }
            if (effect != 0)
                effect = effect->next;
        }
        return 0;
    }
    return 1;
}
