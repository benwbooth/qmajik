#include "qapi.h"
#include "gstate.h"
/* Food-abuse effect cleanup recovered from MAJIK.EXE. */

enum qmajik_food_abuse_rule {
    QMAJIK_FOOD_ABUSE_EFFECT = 129,
    QMAJIK_MINIMUM_NORMAL_FULLNESS = 40,
    QMAJIK_MAXIMUM_NORMAL_FULLNESS = 450
};
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_effect(qmajik_actor far *owner,
                                  qmajik_effect_record far *record);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define food_effect_message ((char near *)&item_command_data + 410)
#else
static char food_effect_message[] = "the effects of food abuse wear off";
#endif

/* Handler: once the hunger record's fullness is back inside the normal range,
   strip every food-abuse effect, telling the hero
   when he is the owner (the original tests the hero twice). */
int clear_food_abuse(qmajik_actor far *owner)
{
    qmajik_effect_record far *food;
    qmajik_effect_record far *effect;

    food = find_record_by_kind(owner->effects, QMAJIK_EFFECT_HUNGER);
    if (food->magnitude >= QMAJIK_MINIMUM_NORMAL_FULLNESS &&
        food->magnitude <= QMAJIK_MAXIMUM_NORMAL_FULLNESS) {
        effect = find_record_by_kind(owner->effects,
                                     QMAJIK_FOOD_ABUSE_EFFECT);
        if (shared_game_state.hero == owner && effect != 0 &&
            shared_game_state.hero == owner)
            write_message_line(food_effect_message);
        while (effect != 0) {
            detach_and_free_effect(owner, effect);
            effect = find_record_by_kind(owner->effects,
                                         QMAJIK_FOOD_ABUSE_EFFECT);
        }
    }
    return 0;
}
