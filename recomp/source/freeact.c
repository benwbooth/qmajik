#include "gstate.h"
/* Actor release and residual-effect cleanup recovered from MAJIK.EXE. */

struct effect_record {
    struct effect_record far *next;
    struct effect_record far *previous;
    int kind;                   /* +0x08 record kind */
    int handler;                /* +0x0a */
    int flags;                  /* +0x0c; 0x80 marks a record already released
                                   to the free list (catalog 2) */
};

/* Creature record view (catalog 3). */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    struct effect_record far *effects;  /* +0x08 the creature's effect chain */
    void far *owner;                    /* +0x0c the creature it was tamed to */
    void far *quarry;                   /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 */
    void far *spare_pointer_a;          /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                    /* +0x1c */
    void far *spare_pointer_b;          /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d bit 0x80 = no longer there */
};

struct display_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1 marks the square changed */
};

struct display_state_record {
    char game_state_head[0x13b];
    struct display_cell far (*cells)[50];  /* +0x13b glyph/attribute grid */
};

#define display_state_record \
    (*(struct display_state_record *)QMAJIK_GAME_DATA_BASE)
extern int remove_actor_effect_chain();

static char freed_message[] = "it is freed";

/* Free a bound (tamed) creature that still exists: clear its owner and
   quarry, strip the kind-0x58 standing order and the kind-0x59/0x81
   records the taming attached, and mark its square changed. Skipped
   when the triggering record was already released (flags word 0x80). */
int release_bound_actor(struct actor_record far *actor,
                        struct effect_record far *effect)
{
    if ((actor->state_flags & 0x80) == 0 && actor->owner != 0 &&
        (effect == 0 || effect->flags != 0x80)) {
        select_record_mode(actor, 1);
        actor->owner = 0;
        actor->quarry = 0;
        write_message_line(freed_message);

        effect = (struct effect_record far *)find_record_by_key_8(
            actor->effects, 0x58);
        if (effect != 0)
            remove_actor_effect_chain(actor, effect);

        effect = (struct effect_record far *)find_record_by_key_8(
            actor->effects, 0x59);
        if (effect != 0) {
remove_residual_effect:
            remove_actor_effect_chain(actor, effect);
        }
        effect = (struct effect_record far *)find_record_by_key_8(
            actor->effects, 0x81);
        if (effect != 0)
            goto remove_residual_effect;
        display_state_record.cells[actor->row][actor->column].flags |= 1;
    }
    return 1;
}
