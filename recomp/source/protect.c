#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Definition-driven protection effect recovered from MAJIK.EXE. */

enum protection_effect_rule {
    PROTECTION_PENALTY_MULTIPLIER = -2,
    PROTECTION_BONUS_SHIFT = 1,
    PROTECTION_DURATION_PER_AMOUNT = 6,
    PROTECTION_EXPIRY_CALLBACK = 142
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define protection_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define shared_protection_state shared_game_state
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_pool_record far *create_protection_record(
    int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern void link_protection_records(qmajik_pool_record far *penalty_effect,
                                    qmajik_pool_record far *bonus_effect);
#endif
#ifndef __clang__
extern void mark_protection_position(unsigned char glyph, int row, int column);
#endif
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char protection_message_buffer[157];
char protection_prefix[] = "the ";
char protection_player_message[] = "you are protected";
char protection_suffix[] = " is protected";
#endif

/* Protect the actor with paired to-hit penalty and resistance-bonus
   records. The pair expires after an amount-scaled delay; the actor's
   square blinks '+' and the action reports who was protected. */
int apply_protection(qmajik_actor far *actor,
                     qmajik_pool_record far *source)
{
    qmajik_pool_record far *bonus_effect;
    qmajik_pool_record far *penalty_effect;
    register unsigned int definition;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    penalty_effect = prepend_effect_record(
        actor, protection_definitions[definition].effect_kind, 0,
        source->magnitude * PROTECTION_PENALTY_MULTIPLIER,
        QMAJIK_TAG_TARGET_TO_HIT_MODIFIER,
        QMAJIK_ACTION_CREATED_RECORD_HANDLER(
            &protection_definitions[definition]));
    penalty_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, actor, 0, 0, penalty_effect,
                        source->magnitude * PROTECTION_DURATION_PER_AMOUNT,
                        PROTECTION_EXPIRY_CALLBACK, 0);

    bonus_effect = create_protection_record(
        protection_definitions[definition].effect_kind, 0,
        source->magnitude << PROTECTION_BONUS_SHIFT,
        QMAJIK_TAG_EFFECT_PROTECTION,
        QMAJIK_ACTION_CREATED_RECORD_HANDLER(
            &protection_definitions[definition]));
    link_protection_records(penalty_effect, bonus_effect);
    mark_protection_position('+', actor->row, actor->column);

    if (shared_protection_state.hero == actor) {
        write_message_line(protection_player_message);
    } else {
        strcpy(protection_message_buffer,
                                 protection_prefix);
        strcat(protection_message_buffer,
                                  describe_related_owner(actor));
        strcat(protection_message_buffer,
                                  protection_suffix);
        write_message_line(protection_message_buffer);
    }
    return 1;
}
