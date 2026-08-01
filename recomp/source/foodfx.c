/* Food-abuse effect cleanup recovered from MAJIK.EXE. */

struct effect_owner {
    char unused_00[8];
    void far *effects;
};

struct effect_record {
    char unused_00[0x12];
    int amount;
};

struct current_actor_state {
    char unused_0000[0x143];
    void far *current_actor;
};

extern struct current_actor_state current_actor_state;
extern struct effect_record far *find_record(void far *records, int kind);
extern void remove_record(struct effect_owner far *owner,
                          struct effect_record far *record);
extern void display_message(char far *message);

static char food_effect_message[] = "the effects of food abuse wear off";

int clear_food_abuse(struct effect_owner far *owner)
{
    struct effect_record far *food;
    struct effect_record far *effect;

    food = find_record(owner->effects, 0x59);
    if (food->amount >= 40 && food->amount <= 450) {
        effect = find_record(owner->effects, 0x81);
        if (current_actor_state.current_actor == owner && effect != 0 &&
            current_actor_state.current_actor == owner)
            display_message(food_effect_message);
        while (effect != 0) {
            remove_record(owner, effect);
            effect = find_record(owner->effects, 0x81);
        }
    }
    return 0;
}
