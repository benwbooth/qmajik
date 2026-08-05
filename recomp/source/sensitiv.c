#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
/* Sensitivity-effect creation recovered from MAJIK.EXE. */

/* Contextual name for the canonical effect supplying sensitivity. */
typedef qmajik_effect_record sensitivity_source;

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
#define current_actor_record \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef __clang__
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char message_buffer[1092] = {0};
static char sensitive_format[] = "you are sensitive to %s";
#endif

enum sensitivity_definition_layout {
    SENSITIVITY_EFFECT_KIND_OFFSET = 21,
    SENSITIVITY_MESSAGE_OFFSET = 27,
    SENSITIVITY_DURATION = 30
};

/* Attach the master variant's effect kind to the actor on the arrival
   tag, expiring after thirty turns, and tell the hero using the variant's
   message pointer. */
int create_sensitivity(void far *actor, sensitivity_source far *item)
{
    void far *effect;
    unsigned int type = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;

    effect = prepend_effect_record(
        actor,
        *(int far *)(master_variant_table +
                     type * QMAJIK_ITEM_VARIANT_BYTES +
                     SENSITIVITY_EFFECT_KIND_OFFSET),
        0, item->magnitude, QMAJIK_TAG_ENTITY_ARRIVAL,
        QMAJIK_HANDLER_SENSITIVITY);
    create_event_record(0, actor, 0, 0, effect, SENSITIVITY_DURATION,
                        QMAJIK_EFFECT_EXPIRY_CALLBACK, 0);
    if (current_actor_record.hero == actor) {
        sprintf(
            message_buffer, sensitive_format,
            *(char far * far *)(master_variant_table +
                                type * QMAJIK_ITEM_VARIANT_BYTES +
                                SENSITIVITY_MESSAGE_OFFSET));
        write_message_line(message_buffer);
    }
    return 1;
}
