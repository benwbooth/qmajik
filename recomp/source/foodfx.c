#include "gstate.h"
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

#define current_actor_state \
    (*(struct current_actor_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain(struct effect_owner far *owner,
                                     struct effect_record far *record);
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define food_effect_message ((char near *)&nd007 + 410)
#else
static char food_effect_message[] = "the effects of food abuse wear off";
#endif

int clear_food_abuse(struct effect_owner far *owner)
{
    struct effect_record far *food;
    struct effect_record far *effect;

    food = find_record_by_key_8(owner->effects, 0x59);
    if (food->amount >= 40 && food->amount <= 450) {
        effect = find_record_by_key_8(owner->effects, 0x81);
        if (current_actor_state.current_actor == owner && effect != 0 &&
            current_actor_state.current_actor == owner)
            write_message_line(food_effect_message);
        while (effect != 0) {
            remove_actor_effect_chain(owner, effect);
            effect = find_record_by_key_8(owner->effects, 0x81);
        }
    }
    return 0;
}
