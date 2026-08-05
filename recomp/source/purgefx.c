#include "qapi.h"
#include "actors.h"
/* Removal of item-name override effects from an actor and carried items. */

extern unsigned char item_definition_data;
/* The forty-byte name slots (catalog: KIND_NAME_SLOTS). */
#define item_name_slots \
    ((unsigned char far * far *) \
        (&item_definition_data + QMAJIK_ITEM_NAME_SLOT_TABLE_OFFSET))
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int clear_bytes(void far *target, unsigned int count);
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif

/* Release every name slot the actor holds: its own name-override effect,
   then one per item in every equipment slot and in its pack. Each fixed-size
   slot is cleared before the owning effect is freed. */
int release_name_slots(qmajik_actor far *actor)
{
    qmajik_item far *record;
    qmajik_item far * far *group;
    qmajik_pool_record far *effect;
    register int index;

    if ((effect = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_NAME_SLOT)) != 0) {
        clear_bytes(item_name_slots[effect->magnitude], QMAJIK_ITEM_NAME_BYTES);
        detach_and_free_effect(actor, effect);
    }

    if (actor->equipment_slots != 0) {
        group = actor->equipment_slots;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            record = *group;
            while (record != 0) {
                if ((effect = find_record_by_kind(record->effects,
                            QMAJIK_EFFECT_NAME_SLOT)) != 0) {
                    clear_bytes(item_name_slots[effect->magnitude],
                                QMAJIK_ITEM_NAME_BYTES);
                    detach_and_free_object_run(record, effect);
                }
                record = record->next;
            }
            ++group;
        }
    }

    if (actor->inventory != 0) {
        record = actor->inventory;
        while (record != 0) {
            if ((effect = find_record_by_kind(record->effects,
                        QMAJIK_EFFECT_NAME_SLOT)) != 0) {
                clear_bytes(item_name_slots[effect->magnitude],
                            QMAJIK_ITEM_NAME_BYTES);
                detach_and_free_object_run(record, effect);
            }
            record = record->next;
        }
    }
    return 0;
}

#undef item_name_slots
