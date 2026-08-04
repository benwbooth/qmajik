/* Actor attachment creation recovered from MAJIK.EXE. */

/*
 * Creature record (49 bytes, see recomp/NAMING.md).  Only the level and
 * the state byte are read here; the rest is the canonical layout.
 */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 the 28-byte stats block */
    void far *inventory;                  /* +0x18 carried-item list */
    void far *slots;                      /* +0x1c equipment-slot pointers */
    char before_stored_moves[4];          /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                     /* +0x24 banked turn credit */
    unsigned char variant;                /* +0x26 variant template index */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 creature level */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b */
    unsigned char column;                 /* +0x2c */
    unsigned char state_flags;            /* +0x2d 0x80 = no longer there */
};

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
extern void attach_record_to_actor(struct actor_record far *actor,
                                   void far *record);
#endif

/* Build a bare effect record of the given kind whose magnitude is the
   creature's level, apply it to the creature (attach_record_to_actor is
   apply_definition_effect in the item TU), then free it again.  Gone
   creatures (state 0x80) are skipped. */
int create_actor_attachment(struct actor_record far *actor, int kind)
{
    void far *record;

    if (actor->state_flags & 0x80)
        return 1;

    record = create_word_record(kind, 0,
                                actor->level, 0, 0);
    attach_record_to_actor(actor, record);
    recycle_node_chain(record);
    return 0;
}
