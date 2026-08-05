#include "gstate.h"
/* Sensitivity-effect creation recovered from MAJIK.EXE. */

/* The applying item effect; its kind indexes the master variant table
   (top bit 0x8000 marks the indexed form) and its magnitude carries the
   sensitivity strength. */
struct source_item {
    struct source_item far *next;     /* +0x00: pool-record chain */
    struct source_item far *previous; /* +0x04 */
    unsigned int kind;                /* +0x08: record kind / master-variant index */
    int handler;                      /* +0x0a: handler-table index */
    int flags;                        /* +0x0c: word the event pump dispatches on */
    int tag;                          /* +0x0e: second identifier */
    int strength;                     /* +0x10 */
    int amount;                       /* +0x12: magnitude - the sensitivity strength */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
#define current_actor_record \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];
extern void far *prepend_effect_record();
extern int create_event_record();
extern int sprintf();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char message_buffer[1092] = {0};
static char sensitive_format[] = "you are sensitive to %s";
#endif

/* Attach the master variant's effect kind (entry word +0x15) to the
   actor on the arrival tag 0x3f0, expiring after thirty turns (event
   kind 0x8e), and tell the hero using the variant's text at +0x1b. */
int create_sensitivity(void far *actor, struct source_item far *item)
{
    void far *effect;
    unsigned int type = item->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;

    effect = prepend_effect_record(
        actor,
        *(int far *)(master_variant_table + type * 33 + 0x15),
        0, item->amount, QMAJIK_TAG_ENTITY_ARRIVAL, 0x73);
    create_event_record(0, actor, 0, 0, effect, 0x1e, 0x8e, 0);
    if (current_actor_record.hero == actor) {
        sprintf(
            message_buffer, sensitive_format,
            *(char far * far *)(master_variant_table + type * 33 + 0x1b));
        write_message_line(message_buffer);
    }
    return 1;
}
