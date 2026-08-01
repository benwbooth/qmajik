/* Conditional actor-damage effect recovered from MAJIK.EXE. */

struct status_record {
    char unused_00[0x0e];
    int maximum_hit_points;
    int hit_points;
};

struct actor_record {
    char unused_00[0x10];
    void far *combat_target;
    struct status_record far *status;
    char unused_18[0x0f];
    unsigned char actor_kind;
    char unused_28[7];
    unsigned char power;
    unsigned char flags;
};

struct effect_record {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int random_below(int limit);
extern void display_message(char far *message);
extern void handle_actor_death(struct actor_record far *actor);

static char stops_fighting_message[] = "it quits fighting you";
static char burning_message[] = "it burns like fire!";
static char pain_message[] = "it wails at the pain!";

int apply_conditional_damage(struct actor_record far *actor,
                             struct effect_record far *effect)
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
            display_message(stops_fighting_message);
            actor->combat_target = 0;
            actor->flags |= 1;
        }
        break;
    }

    actor->status->hit_points -= random_below(effect->amount) + 5;
    if (shared_actor_state.current_actor == actor)
        display_message(burning_message);
    else
        display_message(pain_message);
    if (actor->status->hit_points < 0)
        handle_actor_death(actor);
    return 0;
}
