#include "qapi.h"
#include "items.h"
/* Item-poisoning action recovered from MAJIK.EXE. */

#ifndef __clang__
extern int create_poison_effects();
#endif
#ifndef __clang__
extern int create_record_effect();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern int finish_item_poisoning();
#endif
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char poisoned_message[] =
    "item is now poisoned, spoiled, and unholy ";
#endif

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
    write_message_line(poisoned_message);
    return 0;
}
