#include "gstate.h"
/* Item purification: linked poison/spoil effect removal recovered from MAJIK.EXE. */

/* Effect record head; the kind word is rewritten on the third stage. */
struct purification_effect_head {
    struct purification_effect_head far *next;     /* +0x00: pool-record chain */
    struct purification_effect_head far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: record kind */
};

/* The treated item record; its contents chain pointer at +0x14 is passed
   to the finders as its two halves. */
struct purification_item_overlay {
    struct purification_item_overlay far *next;     /* +0x00: pool-record chain */
    struct purification_item_overlay far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
    int effects_offset;                 /* +0x14: low half of the effects chain pointer */
    int effects_segment;                /* +0x16: high half of the effects chain pointer */
};

extern void far *find_record_by_kind();
extern int detach_and_free_object_run();
extern int finish_item_poisoning();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char first_linked_effect_message[] = "it is less poisoned";
char second_linked_effect_message[] = "it is less spoiled";
char linked_effects_complete_message[] = "item is now pure";
#endif

/* Purify the item: strip its poison-source and spoilage effects, then convert
   a poison-finisher effect to the poisoned-item status, run the poisoning
   finisher, and strip it with its companion effect.
   Messages appear only while the hero is the acting record. */
int apply_actor_linked_effects(struct purification_item_overlay far *source)
{
    struct purification_effect_head far *record;

    record = find_record_by_kind(source->effects_offset,
                                  source->effects_segment,
                                  QMAJIK_POISON_SOURCE_EFFECT);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(first_linked_effect_message);
    }

    record = find_record_by_kind(source->effects_offset,
                                  source->effects_segment,
                                  QMAJIK_SPOILED_ITEM_EFFECT);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(second_linked_effect_message);
    }

    record = find_record_by_kind(source->effects_offset,
                                  source->effects_segment,
                                  QMAJIK_POISON_FINISHER_EFFECT);
    if (record != 0) {
        record->kind = QMAJIK_POISONED_ITEM_EFFECT;
        finish_item_poisoning(source, record);
        detach_and_free_object_run(source, record);
        record = find_record_by_kind(source->effects_offset,
                                      source->effects_segment,
                                      QMAJIK_POISON_ITEM_COMPANION_EFFECT);
        detach_and_free_object_run(source, record);
    }

    if (shared_game_state.focus_actor == shared_game_state.hero)
        write_message_line(linked_effects_complete_message);
    return 1;
}
