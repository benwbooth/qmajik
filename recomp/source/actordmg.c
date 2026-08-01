/* Probabilistic actor-resource damage recovered from MAJIK.EXE. */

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

struct damage_effect {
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
extern void prepare_actor_event(int event);
extern int actor_damage_reduction(struct actor_record far *actor, int kind);
extern void remove_defeated_actor(struct actor_record far *actor);
extern void display_message(char far *message);

char actor_damage_message[] = "you resist some damage";
char actor_resource_message[] = "you are badly hurt";

int apply_probabilistic_actor_damage(struct actor_record far *actor,
                                     struct damage_effect far *effect)
{
    register int amount;
    register int reduction;

    if ((actor->flags & 0x80) != 0)
        return 1;
    if (effect->kind == 0x80)
        return 1;
    if (random_below(2) - 1) {
        amount = effect->amount;
        prepare_actor_event(12);
        if (shared_actor_state.current_actor == actor && random_below(10) < 4)
            display_message(actor_damage_message);

        reduction = actor_damage_reduction(actor, 9);
        if (shared_actor_state.current_actor != actor)
            reduction *= 3;
        reduction = reduction > 90 ? 90 : reduction;
        amount -= amount * reduction / 100;
        amount = amount < 0 ? 0 : amount;

        if (random_below(10) < 6) {
            actor->resource->value -= amount;
            if (shared_actor_state.current_actor == actor)
                display_message(actor_resource_message);
        }
        if (actor->resource->value < 0) {
            remove_defeated_actor(actor);
            return 1;
        }
    }
    return 0;
}
