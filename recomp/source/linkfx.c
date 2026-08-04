#include "gstate.h"
/* Linked-record effect application recovered from MAJIK.EXE. */

struct linked_record {
    char unused_00[8];
    unsigned int kind;
};

struct source_record {
    char unused_00[0x14];
    int key;
    int variant;
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    void far *focus_actor;
    char unused_0139[10];
    void far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();
extern int finish_item_poisoning();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char first_linked_effect_message[] = "it is less poisoned";
char second_linked_effect_message[] = "it is less spoiled";
char linked_effects_complete_message[] = "item is now pure";
#endif

int apply_actor_linked_effects(struct source_record far *source)
{
    struct linked_record far *record;

    record = find_record_by_key_8(source->key, source->variant, 0x801d);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_actor_state.focus_actor == shared_actor_state.current_actor)
            write_message_line(first_linked_effect_message);
    }

    record = find_record_by_key_8(source->key, source->variant, 0x3c);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_actor_state.focus_actor == shared_actor_state.current_actor)
            write_message_line(second_linked_effect_message);
    }

    record = find_record_by_key_8(source->key, source->variant, 0x3d);
    if (record != 0) {
        record->kind = 0x8032;
        finish_item_poisoning(source, record);
        detach_and_free_object_run(source, record);
        record = find_record_by_key_8(source->key, source->variant, 0x3e);
        detach_and_free_object_run(source, record);
    }

    if (shared_actor_state.focus_actor == shared_actor_state.current_actor)
        write_message_line(linked_effects_complete_message);
    return 1;
}
