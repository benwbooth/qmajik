#include "qapi.h"
#include "items.h"
#include "effects.h"
/* Definition-driven potion effect adjustment recovered from MAJIK.EXE. */

enum potion_adjustment_rule {
    POTION_DAMAGE_DIVISOR = 2,
    POTION_DAMAGE_MAXIMUM = 10,
    POTION_TO_HIT_MULTIPLIER = 5,
    POTION_TO_HIT_MAXIMUM = 50,
    POTION_POWER_MAXIMUM = 10
};

extern unsigned char master_variant_table_end;
#define potion_definitions \
    ((qmajik_action_definition far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#ifndef potion_message_buffer
extern char far shared_message_buffer[];
#define potion_message_buffer shared_message_buffer
#endif

#ifndef potion_is_text
static char potion_is_text[] = " is ";
#endif
#ifndef potion_the_text
static char potion_the_text[] = "the";
#endif
static char potion_no_effect[] = "nothing happens!";
static char potion_fades[] = "it glows and fades!";

/* Pour a potion over an item: find the item's effect of the potion
   definition's kind and grow it by the scaled amount.  The item-boost
   kinds are capped — damage (0x9a, halved, up to 10), to-hit (0x99,
   times five, up to 50) and power (0x9b, up to 10) — and a capped-out
   or missing effect just glows and fades. */
int apply_potion_effect(qmajik_item far *item,
                        qmajik_pool_record far *potion)
{
    qmajik_pool_record far *effect;
    register int amount;
    register unsigned int definition;

    definition = potion->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    effect = 0;
    effect = find_record_by_kind(
        item->effects, potion_definitions[definition].effect_kind);
    if (effect == 0) {
        write_message_line(potion_no_effect);
        return 0;
    }

    amount = potion->magnitude;
    amount = (potion_definitions[definition].flags &
              QMAJIK_DEFINITION_REDUCES_AMOUNT) != 0
                 ? amount / QMAJIK_DEFINITION_REDUCTION_DIVISOR +
                       QMAJIK_DEFINITION_REDUCTION_BASE
                 : amount;
    amount = (potion_definitions[definition].flags &
              QMAJIK_DEFINITION_QUADRUPLES_AMOUNT) != 0
                 ? amount << QMAJIK_DEFINITION_QUADRUPLE_SHIFT
                 : amount;
    amount = (potion_definitions[definition].flags &
              QMAJIK_DEFINITION_NEGATES_AMOUNT) != 0
                 ? amount * -1
                 : amount;

    if (potion_definitions[definition].effect_kind ==
        QMAJIK_EFFECT_DAMAGE_BONUS) {
        amount /= POTION_DAMAGE_DIVISOR;
        if (amount == 0)
            amount = QMAJIK_DEFINITION_REDUCTION_BASE;
        if (effect->magnitude + amount > POTION_DAMAGE_MAXIMUM)
            amount = 0;
    }
    if (potion_definitions[definition].effect_kind ==
        QMAJIK_EFFECT_TO_HIT_BONUS) {
        amount *= POTION_TO_HIT_MULTIPLIER;
        if (effect->magnitude + amount > POTION_TO_HIT_MAXIMUM)
            amount = 0;
    }
    if (potion_definitions[definition].effect_kind ==
            QMAJIK_EFFECT_POWER_BONUS &&
        effect->magnitude + amount > POTION_POWER_MAXIMUM)
        amount = 0;

    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
    if (amount != 0) {
        strcpy(potion_message_buffer, potion_the_text);
        strcat(potion_message_buffer, format_item_display_name(item));
        strcat(potion_message_buffer, potion_is_text);
        strcat(
            potion_message_buffer,
            potion_definitions[definition].gone_text);
        write_message_line(potion_message_buffer);
        effect->magnitude += amount;
    } else {
        write_message_line(potion_fades);
    }
    return 1;
}


#undef potion_definitions
