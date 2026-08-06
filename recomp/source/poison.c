#include "qapi.h"
#include "items.h"
#include "statdata.h"
/* Item-poisoning action recovered from MAJIK.EXE. */



/* Poison the item outright: attach the poison and record effects, turn
   the treated effect into the poisoned-item status, run the poisoning
   finisher, and strip the leftover companion effect. */
int poison_item(qmajik_item far *owner, qmajik_effect_record far *item)
{
    create_poison_effects(owner, item);
    create_record_effect(owner, item);
    item->kind = QMAJIK_POISONED_ITEM_EFFECT;
    finish_item_poisoning(owner, item);

    item = find_record_by_kind(owner->effects,
                               QMAJIK_POISON_ITEM_COMPANION_EFFECT);
    if (item != 0)
        detach_and_free_object_run(owner, item);
    write_message_line(poisoned_item_message);
    return 0;
}
