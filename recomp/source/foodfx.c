#include "gstate.h"
/* Food-abuse effect cleanup recovered from MAJIK.EXE. */

/* Creature record head (catalog 3). */
struct effect_owner {
    struct effect_owner far *next;
    struct effect_owner far *previous;
    void far *effects;              /* +0x08 the creature's effect chain */
};

/* Effect record (recomp/NAMING.md): the kind-0x59 hunger record keeps
   the eater's fullness in its magnitude word; kind-0x81 records mark
   food abuse. */
struct effect_record {
    struct effect_record far *next;
    struct effect_record far *previous;
    unsigned int kind;              /* +0x08 searched by find_record_by_key_8 */
    unsigned int handler;           /* +0x0a */
    unsigned int flags;             /* +0x0c */
    unsigned int tag;               /* +0x0e */
    unsigned int strength;          /* +0x10 */
    int fullness;                   /* +0x12 magnitude */
};

/* Game-state view (catalog 11). */
struct foodfx_shared_state {
    char game_state_head[0x143];
    void far *hero;                 /* +0x143 the hero pointer */
};

#define foodfx_shared \
    (*(struct foodfx_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain(struct effect_owner far *owner,
                                     struct effect_record far *record);
extern int write_message_line(char far *message);

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define food_effect_message ((char near *)&nd007 + 410)
#else
static char food_effect_message[] = "the effects of food abuse wear off";
#endif

/* Handler: once fullness (the kind-0x59 hunger record) is back inside
   40..450, strip every kind-0x81 food-abuse effect, telling the hero
   when he is the owner (the original tests the hero twice). */
int clear_food_abuse(struct effect_owner far *owner)
{
    struct effect_record far *food;
    struct effect_record far *effect;

    food = find_record_by_key_8(owner->effects, 0x59);
    if (food->fullness >= 40 && food->fullness <= 450) {
        effect = find_record_by_key_8(owner->effects, 0x81);
        if (foodfx_shared.hero == owner && effect != 0 &&
            foodfx_shared.hero == owner)
            write_message_line(food_effect_message);
        while (effect != 0) {
            remove_actor_effect_chain(owner, effect);
            effect = find_record_by_key_8(owner->effects, 0x81);
        }
    }
    return 0;
}
