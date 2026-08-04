/* Accumulated effect-resistance check recovered from MAJIK.EXE. */

/* Effect record whose magnitude joins the resistance total. */
struct effect_record {
    struct effect_record far *next;     /* +0x00: pool-record chain */
    struct effect_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the resistance share */
};

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4); the fourth base stat feeds the resist total. */
struct status_record {
    unsigned char stat_copy[6];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base_first[3]; /* +0x06: the first three base stats */
    unsigned char resistance_class;    /* +0x09: fourth base stat; scales the 0x41b total */
};

/* Partial view of a creature record (catalog section 3). */
struct actor_record {
    struct actor_record far *next;      /* +0x00: pool-record chain */
    struct actor_record far *previous;  /* +0x04 */
    struct effect_record far *effects;  /* +0x08: the creature's effect chain */
    void far *target;                   /* +0x0c: actor link (chase target) */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct status_record far *status;   /* +0x14: 28-byte stats/kind block */
};

extern struct effect_record far *find_record_by_key_14(
    struct effect_record far *record, int kind);
extern int random_below();
extern int total_actor_effect();

/* Roll d100 against the actor's spell resistance: the sum of every
   effect tagged 0x412 (protection) or 0x40e, plus its 0x41b effect
   total scaled by the fourth base stat.  find_record_by_key_14 searches
   the tag word at +0x0e.  Returns nonzero when the actor resists. */
int effect_resistance_succeeds(struct actor_record far *actor)
{
    struct effect_record far *effect;
    register int resistance;

    resistance = 0;
    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_key_14(effect, 0x412);
        if (effect != 0)
            resistance += effect->amount;
        if (effect != 0)
            effect = effect->next;
    }

    effect = actor->effects;
    while (effect != 0) {
        effect = find_record_by_key_14(effect, 0x40e);
        if (effect != 0)
            resistance += effect->amount;
        if (effect != 0)
            effect = effect->next;
    }

    return random_below(100) <
           total_actor_effect(actor, 0x41b,
                           actor->status->resistance_class) + resistance;
}
