#include "qapi.h"
#include "gstate.h"
/* Item purification: linked poison/spoil effect removal recovered from MAJIK.EXE. */

typedef qmajik_effect_record purification_effect;

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int finish_item_poisoning();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char first_linked_effect_message[] = "it is less poisoned";
char second_linked_effect_message[] = "it is less spoiled";
char linked_effects_complete_message[] = "item is now pure";
#endif

/* Purify the item: strip its poison-source and spoilage effects, then convert
   a poison-finisher effect to the poisoned-item status, run the poisoning
   finisher, and strip it with its companion effect.
   Messages appear only while the hero is the acting record. */
int apply_actor_linked_effects(qmajik_pool_record far *source)
{
    purification_effect far *record;

    record = find_record_by_kind(
                                  QMAJIK_FAR_POINTER_WORDS(
                                      source->contents).offset,
                                  QMAJIK_FAR_POINTER_WORDS(
                                      source->contents).segment,
                                  QMAJIK_POISON_SOURCE_EFFECT);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(first_linked_effect_message);
    }

    record = find_record_by_kind(
                                  QMAJIK_FAR_POINTER_WORDS(
                                      source->contents).offset,
                                  QMAJIK_FAR_POINTER_WORDS(
                                      source->contents).segment,
                                  QMAJIK_SPOILED_ITEM_EFFECT);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(second_linked_effect_message);
    }

    record = find_record_by_kind(
                                  QMAJIK_FAR_POINTER_WORDS(
                                      source->contents).offset,
                                  QMAJIK_FAR_POINTER_WORDS(
                                      source->contents).segment,
                                  QMAJIK_POISON_FINISHER_EFFECT);
    if (record != 0) {
        record->kind = QMAJIK_POISONED_ITEM_EFFECT;
        finish_item_poisoning(source, record);
        detach_and_free_object_run(source, record);
        record = find_record_by_kind(
                                      QMAJIK_FAR_POINTER_WORDS(
                                          source->contents).offset,
                                      QMAJIK_FAR_POINTER_WORDS(
                                          source->contents).segment,
                                      QMAJIK_POISON_ITEM_COMPANION_EFFECT);
        detach_and_free_object_run(source, record);
    }

    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(linked_effects_complete_message);
    return 1;
}
