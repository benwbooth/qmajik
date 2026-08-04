#include "gstate.h"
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

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
extern int play_sound_effect();
extern int count_effect_amount();
extern void far * destroy_actor();
extern int write_message_line();

char actor_damage_message[] = "you are on fire";
char actor_resource_message[] = "you are burned";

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
        play_sound_effect(12);
        if (shared_actor_state.current_actor == actor && random_below(10) < 4)
            write_message_line(actor_damage_message);

        reduction = count_effect_amount(actor, 9);
        if (shared_actor_state.current_actor != actor)
            reduction *= 3;
        reduction = reduction > 90 ? 90 : reduction;
        amount -= amount * reduction / 100;
        amount = amount < 0 ? 0 : amount;

        if (random_below(10) < 6) {
            actor->resource->value -= amount;
            if (shared_actor_state.current_actor == actor)
                write_message_line(actor_resource_message);
        }
        if (actor->resource->value < 0) {
            destroy_actor(actor);
            return 1;
        }
    }
    return 0;
}
