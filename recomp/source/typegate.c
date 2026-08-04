/* Type-gated actor effect dispatch recovered from MAJIK.EXE. */

/* Creature record (49 bytes, catalog 3). */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 */
    unsigned char variant;          /* +0x26 variant template index */
    unsigned char kind_index;       /* +0x27 creature-kind index */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    char row;                       /* +0x2b */
    char column;                    /* +0x2c */
    char state_flags;               /* +0x2d */
    char glyph;                     /* +0x2e */
    char temperament;               /* +0x2f */
    unsigned char modes;            /* +0x30 bit 0x02 makes tame_monster shrug off */
};

struct effect_record {
    struct effect_record far *next;
    struct effect_record far *previous;
    unsigned int kind;              /* +0x08; top bit set: low fifteen bits index the
                                       master variant table at 0x4_CA50 (catalog 7) */
};

/* One 33-byte master variant-table entry; the gate reads only the
   creature kind/variant pair at +0x17/+0x19. */
struct type_definition {
    char ring_expiry_fields[0x17];  /* leading fields other effect families read */
    unsigned int creature_kind;     /* +0x17 creature kind the effect applies to */
    int creature_variant;           /* +0x19 required variant; negative accepts any */
    char expiry_tail[6];            /* +0x1b trailing master-table fields */
};

extern struct type_definition far master_variant_table[];
#ifdef QMAJIK_TAME_TYPE_TRANSLATION_UNIT
#define apply_type_matched_effect tame_monster
#else
extern void apply_type_matched_effect(struct actor_record far *actor,
                                      struct effect_record far *effect);
#endif

/* Master-table gate: the effect's kind word names a variant entry;
   when the creature's kind index (and variant, if the entry demands
   one) matches, clear modes bit 0x02 -- the flag tame_monster reports
   "no effect" on -- and run the gated action (tame_monster in this
   translation unit). */
int apply_effect_if_type_matches(struct actor_record far *actor,
                                 struct effect_record far *effect)
{
    register unsigned int entry_index;

    entry_index = effect->kind & 0x7fff;
    if ((unsigned int)actor->kind_index == master_variant_table[entry_index].creature_kind &&
        ((master_variant_table[entry_index].creature_variant >= 0 &&
          (unsigned int)actor->variant == master_variant_table[entry_index].creature_variant) ||
         master_variant_table[entry_index].creature_variant < 0)) {
        actor->modes &= 0xfd;
        apply_type_matched_effect(actor, effect);
    }
    return 1;
}
