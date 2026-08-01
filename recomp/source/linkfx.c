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

extern struct shared_actor_state_record shared_actor_state;
extern struct linked_record far *find_linked_record(int key, int variant,
                                                    unsigned int kind);
extern void apply_linked_record(struct source_record far *source,
                                struct linked_record far *record);
extern void transform_linked_record(struct source_record far *source,
                                    struct linked_record far *record);
extern void display_message(char far *message);

char first_linked_effect_message[] = "the first effect ends";
char second_linked_effect_message[] = "the second effect ends";
char linked_effects_complete_message[] = "the linked effects are complete";

int apply_actor_linked_effects(struct source_record far *source)
{
    struct linked_record far *record;

    record = find_linked_record(source->key, source->variant, 0x801d);
    if (record != 0) {
        apply_linked_record(source, record);
        if (shared_actor_state.focus_actor == shared_actor_state.current_actor)
            display_message(first_linked_effect_message);
    }

    record = find_linked_record(source->key, source->variant, 0x3c);
    if (record != 0) {
        apply_linked_record(source, record);
        if (shared_actor_state.focus_actor == shared_actor_state.current_actor)
            display_message(second_linked_effect_message);
    }

    record = find_linked_record(source->key, source->variant, 0x3d);
    if (record != 0) {
        record->kind = 0x8032;
        transform_linked_record(source, record);
        apply_linked_record(source, record);
        record = find_linked_record(source->key, source->variant, 0x3e);
        apply_linked_record(source, record);
    }

    if (shared_actor_state.focus_actor == shared_actor_state.current_actor)
        display_message(linked_effects_complete_message);
    return 1;
}
