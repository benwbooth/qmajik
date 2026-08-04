/* Kind-matched effect total over creature and equipment recovered from MAJIK.EXE. */

/* Partial pool-record view of one effect; +0x08 is the kind matched. */
struct effect_record {
    struct effect_record far *next;     /* +0x00 */
    struct effect_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: the kind find_record_by_key_8 matches */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: what the total sums */
};

/* Partial item-family view of an equipped record (recomp/NAMING.md). */
struct item_record {
    struct item_record far *next;       /* +0x00: rest of the slot's chain */
    struct item_record far *previous;   /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    int flags;                          /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    struct effect_record far *effects;  /* +0x14: the item's effect chain */
};

/* Partial creature-record view: effect chain and equipment slots. */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    struct effect_record far *effects;  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    void far *inventory;                /* +0x18 */
    struct item_record far * far *equipment;    /* +0x1c: sixteen slot pointers */
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_key_8();
#else
extern void far * find_record_by_key_8();
#endif

/* Sum the magnitudes of every kind-matched effect on the creature itself
   and on everything chained in its sixteen equipment slots, capped at 100.
   The damage handlers read the answer as a resistance percentage. */
int count_effect_amount(struct actor_record far *actor, int kind)
{
    struct item_record far *item;
    struct item_record far * far *slot;
    struct effect_record far *effect;
    int index;
    register int total;
    register int wanted_kind;

    wanted_kind = kind;
    total = 0;
    effect = find_record_by_key_8(actor->effects, wanted_kind);
    while (effect != 0) {
        total += effect->magnitude;
        effect = effect->next;
        effect = find_record_by_key_8(effect, wanted_kind);
    }

    if (actor->equipment != 0) {
        slot = actor->equipment;
        for (index = 0; index < 16; ++index) {
            item = *slot;
            while (item != 0) {
                effect = find_record_by_key_8(item->effects, wanted_kind);
                while (effect != 0) {
                    total += effect->magnitude;
                    effect = effect->next;
                    effect = find_record_by_key_8(effect, wanted_kind);
                }
                item = item->next;
            }
            ++slot;
        }
    }
    total = total > 100 ? 100 : total;
    return total;
}
