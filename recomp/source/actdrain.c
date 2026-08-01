/* Actor-resource drain handler recovered from MAJIK.EXE. */

struct actor_resource {
    char unused_00[0x10];
    int value;
};

struct actor_record {
    char unused_00[0x14];
    struct actor_resource far *resource;
    char unused_18[0x15];
    unsigned char flags;
};

struct drain_effect {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int random_below(int limit);
extern void display_message(char far *message);
extern void finish_drain_effect(struct actor_record far *actor,
                                struct drain_effect far *effect);
extern int actor_drain_reduction(struct actor_record far *actor, int kind);
extern void remove_defeated_actor(struct actor_record far *actor);

char drain_start_message[] = "you feel weaker";
char drain_continue_message[] = "the weakness continues";

int apply_actor_resource_drain(struct actor_record far *actor,
                               struct drain_effect far *effect)
{
    register int amount;
    register int reduction;

    if ((actor->flags & 0x80) != 0)
        return 1;
    if (effect->kind != 0x80 && random_below(10) >= 6) {
        if (shared_actor_state.current_actor == actor)
            display_message(drain_start_message);

        amount = effect->amount - effect->amount / 4 - 1;
        if (amount <= 2) {
            finish_drain_effect(actor, effect);
        } else {
            effect->amount = amount;
            if (shared_actor_state.current_actor == actor &&
                random_below(10) < 4)
                display_message(drain_continue_message);

            reduction = actor_drain_reduction(actor, 0x41);
            if (shared_actor_state.current_actor != actor)
                reduction *= 3;
            reduction = reduction > 90 ? 90 : reduction;
            amount -= amount * reduction / 100;
            amount = amount < 0 ? 0 : amount;
            actor->resource->value -= amount;
            if (actor->resource->value < 0) {
                remove_defeated_actor(actor);
                return 1;
            }
        }
    }
    return 0;
}
