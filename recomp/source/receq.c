/* Record and effect-chain equality test recovered from MAJIK.EXE. */

/* Effect record on an item's chain: the shared header words. */
struct effect_record {
    struct effect_record far *next;
    struct effect_record far *previous;
    int kind;                   /* +0x08: record kind, the find-by-kind key */
    int handler;                /* +0x0a: handler table index */
    int flags;                  /* +0x0c */
    int tag;                    /* +0x0e: second identifier */
    int strength;               /* +0x10 */
    int magnitude;              /* +0x12 */
};

/* Item record view of the fields the comparison reads. */
struct comparable_record {
    struct comparable_record far *next;
    struct comparable_record far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    int flags;                  /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct effect_record far *effects;  /* +0x14: the item's effect chain */
};

extern void far *find_record_by_key_8();

/* Decide whether two items may NOT stack: 1 when they differ, 0 when
   they match. They must agree on appearance, class, variant, flag word,
   and kind, and every effect of the first (kind-10 quantities aside)
   must find a same-kind effect on the second agreeing in handler,
   flags, tag, and strength -- an enchantment (kind 4) must match its
   magnitude too. invadd.c calls this through inventory_items_match. */
int records_are_different(struct comparable_record far *first,
                          struct comparable_record far *second)
{
    struct effect_record far *effect;
    struct effect_record far *matching;

    if (first->appearance == second->appearance &&
        first->item_class == second->item_class &&
        first->variant == second->variant &&
        first->flags == second->flags &&
        first->kind == second->kind) {
        effect = first->effects;
        while (effect != 0) {
            if (effect->kind != 10) {
                matching = find_record_by_key_8(second->effects, effect->kind);
                if (matching == 0 ||
                    effect->handler != matching->handler ||
                    effect->flags != matching->flags ||
                    effect->tag != matching->tag ||
                    effect->strength != matching->strength ||
                    (effect->kind == 4 && effect->magnitude != matching->magnitude))
                    return 1;
            }
            if (effect != 0)
                effect = effect->next;
        }
        return 0;
    }
    return 1;
}
