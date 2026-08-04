/* Effect-chain tag runners recovered from MAJIK.EXE (MAJIK+0x7321/0x73F3/0x74BE). */

/* Effect record view: handler at +0x0a, run flags at +0x0c (bit 1 chains
   a run on, 0x80 = freed), tag at +0x0e -- the identifier the runners
   match. */
struct effect_node {
    struct effect_node far *next;
    struct effect_node far *previous;
    int kind;
    int handler;
    unsigned flags;
    int tag;
};

typedef int (far *action_node_handler)(void far *context,
                                       struct effect_node far *node);

extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define action_node_handlers \
    ((action_node_handler far *)(&master_variant_table_end + 1584U))

/* ANY_EFFECT_HANDLES (MAJIK+0x7321): walks an effect chain and calls the
   handler of every record carrying the wanted tag; a handler returning
   non-zero stops the walk and answers 1. Records travel in runs (flag
   bit 1 chains them); a run head marked 0x80 is skipped past. */
int any_effect_handles(struct effect_node far *node, int wanted_tag,
                       void far *context)
{
    struct effect_node far *next;
    struct effect_node far *after_run;

    if (node == 0)
        return 0;
    while (node != 0) {
        next = node->next;
        after_run = next;
        while (after_run != 0 && (after_run->flags & 1) != 0)
            after_run = after_run->next;
        if (after_run != 0)
            after_run = after_run->next;
        if (node->tag == wanted_tag && node->handler != 0 &&
            action_node_handlers[node->handler](context, node) != 0)
            return 1;
        if (next != 0 && next->flags != 0x80)
            node = next;
        else
            node = after_run;
    }
    return 0;
}

/* Item variant descriptor, 33 bytes (recomp/NAMING-catalog.md section 7).
   Only the flags word is read here: 0x8000 stops the item walk. */
struct variant_descriptor {
    char untraced_lead[4];         /* +0x00: no reader in the recovered source */
    int armour_count;              /* +0x04: armour dice */
    int armour_faces;              /* +0x06 */
    int armour_base;               /* +0x08 */
    char untraced_mid[8];          /* +0x0a: no reader in the recovered source */
    unsigned char rank;            /* +0x12: entry rank */
    unsigned char grade;           /* +0x13 */
    unsigned char appearance;      /* +0x14 */
    void far *enchantments;        /* +0x15 */
    void far *properties;          /* +0x19 */
    unsigned categories;           /* +0x1d */
    unsigned flags;                /* +0x1f: 0x8000 = effects stop at this item */
};

/* Item kind entry, 11 bytes: the variant table hangs at +0x05. */
struct item_kind_entry {
    char untraced[5];              /* no reader in the recovered source */
    struct variant_descriptor far *variants;
    char rank_flags[2];            /* +0x09 */
};

/* Item record view (recomp/NAMING.md): class/kind/variant name its
   descriptor; the effect chain hangs at +0x14. */
struct tagged_item {
    struct tagged_item far *next;
    struct tagged_item far *previous;
    int level;                     /* +0x08 */
    unsigned char quality;         /* +0x0a */
    unsigned char appearance;      /* +0x0b */
    unsigned char grade;           /* +0x0c */
    unsigned char row;             /* +0x0d */
    unsigned char column;          /* +0x0e */
    unsigned char variant;         /* +0x0f: variant within the kind's table */
    unsigned flags;                /* +0x10: bit 1 chains a pile on; 0x80 = freed */
    unsigned char kind;            /* +0x12: kind within the class table */
    unsigned char item_class;      /* +0x13: which class table */
    struct effect_node far *effects;
};

extern unsigned char nd003a;
/* The per-class kind tables at image 0x44C67, four bytes an entry. */
#define action_kinds \
    ((struct item_kind_entry far * far *)(&nd003a + 16765U))

/* RUN_TAG_ITEMS (MAJIK+0x73F3): runs the wanted tag over an item's effect
   chain and over the items chained behind it (flag bit 1), until a freed
   record or a descriptor whose 0x8000 flag says effects stop here. */
int run_tag_items(struct tagged_item far *record,
                                int wanted_tag)
{
    struct variant_descriptor far *descriptor;
    struct item_kind_entry far *kind_entry;
    register int answer;
    register int stop;

    if (record == 0)
        return 0;
    answer = 0;
    kind_entry = action_kinds[record->item_class] + record->kind;
    descriptor = kind_entry->variants + record->variant;
    stop = answer;
    if ((descriptor->flags & 0x8000) != 0)
        stop = 1;
    while (record != 0) {
        answer = any_effect_handles(record->effects, wanted_tag, record);
        if (record->flags == 0x80)
            break;
        if (stop != 0)
            break;
        if ((record->flags & 1) == 0)
            break;
        record = record->next;
    }
    return answer;
}

/* Holder view: its own effect chain hangs at +0x08. */
struct effect_holder {
    struct effect_holder far *next;
    struct effect_holder far *previous;
    struct effect_node far *effects;
};

/* RUN_TAG_HOLDER (MAJIK+0x74BE): runs the wanted tag over a holder's own
   effect chain; the answer is discarded. */
int run_tag_holder(struct effect_holder far *owner, int wanted_tag)
{
    any_effect_handles(owner->effects, wanted_tag, owner);
    return 0;
}
