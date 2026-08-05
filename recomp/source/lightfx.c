#include "qapi.h"
#include "gstate.h"
#include "effects.h"
#include "legacyio.h"
/* Definition-driven light effect recovered from MAJIK.EXE. */

enum light_effect_rule {
    LIGHT_AMOUNT_DIVISOR = 10,
    LIGHT_AMOUNT_BASE = 1,
    LIGHT_MAGNITUDE_MULTIPLIER = 25,
    LIGHT_DURATION_PER_AMOUNT = 200,
    LIGHT_ARRIVAL_HANDLER = 108,
    LIGHT_DEPARTURE_HANDLER = 109,
    LIGHT_EXPIRY_CALLBACK = 146
};

extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define light_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define shared_light_state shared_game_state
#ifndef __clang__
extern void far *attach_item_effect();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_pool_record far *create_light_record(
    int kind, int strength, int magnitude, int tag, int handler);
#endif
#ifndef __clang__
extern void link_light_records(qmajik_pool_record far *record,
                               qmajik_pool_record far *following);
#endif
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern void apply_effect_at_compact_position(qmajik_item far *position,
                               qmajik_pool_record far *record);
#endif
#ifndef __clang__
extern int create_event_record();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char light_message_buffer[157];
char light_message_format[] = "you see the light %s";
#endif

/* Attach paired arrival/departure light effects to the placed item,
   report visible light, spread it at the square, and schedule expiry
   using the definition's duration plus an amount-scaled lifetime. */
int apply_light(qmajik_item far *position,
                qmajik_pool_record far *source)
{
    qmajik_pool_record far *leaving_effect;
    qmajik_pool_record far *arrival_effect;
    register unsigned int definition;

    definition = source->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    arrival_effect = attach_item_effect(
        position, light_definitions[definition].effect_kind, 0,
        (source->magnitude / LIGHT_AMOUNT_DIVISOR + LIGHT_AMOUNT_BASE) *
            LIGHT_MAGNITUDE_MULTIPLIER,
        QMAJIK_TAG_ENTITY_ARRIVAL, LIGHT_ARRIVAL_HANDLER);
    arrival_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    leaving_effect = create_light_record(
        light_definitions[definition].effect_kind, 0,
        (source->magnitude / LIGHT_AMOUNT_DIVISOR + LIGHT_AMOUNT_BASE) *
            LIGHT_MAGNITUDE_MULTIPLIER,
        QMAJIK_TAG_DEPARTURE, LIGHT_DEPARTURE_HANDLER);
    link_light_records(arrival_effect, leaving_effect);

    if (position_is_in_view(position->row, position->column) != 0 &&
        can_see_coordinate(shared_light_state.hero,
                            position->row, position->column) != 0) {
        sprintf(light_message_buffer, light_message_format,
                             light_definitions[definition].gone_text);
        write_message_line(light_message_buffer);
    }

    apply_effect_at_compact_position(position, arrival_effect);
    create_event_record(0, 0, 0, position, arrival_effect,
                   QMAJIK_ACTION_DURATION_SCALE(
                       &light_definitions[definition]) +
                       source->magnitude * LIGHT_DURATION_PER_AMOUNT,
                   LIGHT_EXPIRY_CALLBACK, 0);
    return 0;
}
