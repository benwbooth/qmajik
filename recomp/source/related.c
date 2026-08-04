/* Related-record selection and application recovered from MAJIK.EXE. */

/* Full creature-record view (recomp/NAMING.md).  The effect-chain
   pointer at +0x08 appears as its two halves because the walk below
   hands them to find_record_by_key_8 as separate words. */
struct related_owner {
    struct related_owner far *next;     /* +0x00 */
    struct related_owner far *previous; /* +0x04 */
    int effects_offset;                 /* +0x08: low word of the effect-chain pointer */
    int effects_segment;                /* +0x0a: high word of the effect-chain pointer */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f: chase-ladder rank */
};

extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();

/* The eleven effect kinds stripped by the sweep below. */
#ifdef QMAJIK_NATIVE_DATA_C0F48
#define related_kinds (*(int near (*)[11])((unsigned char near *)&nd004 + 13742))
#else
int related_kinds[11];
#endif

/* Strips each of the eleven listed effect kinds from the creature's
   effect chain (the chain pointer is passed as its offset and segment
   words, rebuilding the far pointer on the callee's stack). */
int apply_all_related_records(struct related_owner far *owner)
{
    register int index;
    void far *related;

    for (index = 0; index < 11; ++index) {
        if ((related = find_record_by_key_8(owner->effects_offset,
                                           owner->effects_segment,
                                           related_kinds[index])) != 0)
            remove_actor_effect_chain(owner, related);
    }
    return 0;
}
