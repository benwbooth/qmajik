/* Three-stage actor resource restoration recovered from MAJIK.EXE. */

struct actor_resources {
    unsigned char maximum_second;
    unsigned char maximum_third;
    char unused_02[4];
    unsigned char current_second;
    unsigned char current_third;
    char unused_08[16];
    unsigned char minimum_first;
    unsigned char current_first;
};

struct actor_record {
    char unused_00[8];
    void far *effects;
    char unused_0c[8];
    struct actor_resources far *resources;
};

struct source_effect {
    char unused_00[0x12];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern void far *find_record(void far *records, int kind);
extern void remove_actor_effect(struct actor_record far *actor,
                                void far *effect);
extern void display_message(char far *message);

char restore_first_message[] = "one condition improves";
char restore_second_message[] = "another condition improves";
char restore_third_message[] = "a final condition improves";

int restore_actor_resources(struct actor_record far *actor,
                            struct source_effect far *source)
{
    void far *effect;
    register int remaining;

    if ((effect = find_record(actor->effects, 0x86)) != 0)
        remove_actor_effect(actor, effect);

    remaining = source->amount / 10 + 1;
    while (remaining != 0 &&
           actor->resources->current_first >
               actor->resources->minimum_first) {
        actor->resources->current_first--;
        remaining--;
        if (shared_actor_state.current_actor == actor)
            display_message(restore_first_message);
    }

    while (remaining != 0 &&
           actor->resources->current_second <
               actor->resources->maximum_second) {
        actor->resources->current_second++;
        remaining--;
        if (shared_actor_state.current_actor == actor)
            display_message(restore_second_message);
    }

    while (remaining != 0 &&
           actor->resources->current_third <
               actor->resources->maximum_third) {
        actor->resources->current_third++;
        remaining--;
        if (shared_actor_state.current_actor == actor)
            display_message(restore_third_message);
    }
    return 0;
}
