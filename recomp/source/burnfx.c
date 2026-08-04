#include "gstate.h"
/* Conditional actor-damage effect recovered from MAJIK.EXE. */

struct status_record {
    char unused_00[0x0e];
    int maximum_hit_points;
    int hit_points;
};

struct burn_actor_record {
    char unused_00[0x10];
    void far *combat_target;
    struct status_record far *status;
    char unused_18[0x0f];
    unsigned char actor_kind;
    char unused_28[7];
    unsigned char power;
    unsigned char flags;
};

struct burn_effect_record {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct burn_shared_actor_state_record {
    char unused_0000[0x143];
    struct burn_actor_record far *current_actor;
};

#define burn_shared_actor_state \
    (*(struct burn_shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)

static char stops_fighting_message[] = "it quits fighting you";
static char burning_message[] = "it burns like fire!";
static char pain_message[] = "it wails at the pain!";

int apply_conditional_damage(struct burn_actor_record far *actor,
                             struct burn_effect_record far *effect)
{
    switch (effect->kind) {
    case 0x8087:
        if (actor->power < 6)
            return 0;
        break;
    case 0x8088:
        if (actor->power > 2)
            return 0;
        break;
    case 0x8089:
        if (actor->actor_kind != 0x0b)
            return 0;
        if (actor->status->hit_points <
            actor->status->maximum_hit_points / 3) {
            write_message_line(stops_fighting_message);
            actor->combat_target = 0;
            actor->flags |= 1;
        }
        break;
    }

    actor->status->hit_points -= random_below(effect->amount) + 5;
    if (burn_shared_actor_state.current_actor == actor)
        write_message_line(burning_message);
    else
        write_message_line(pain_message);
    if (actor->status->hit_points < 0)
        destroy_actor(actor);
    return 0;
}
