#include "items.h"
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
    ((action_node_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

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
        if (next != 0 && next->flags != QMAJIK_RECORD_FREED)
            node = next;
        else
            node = after_run;
    }
    return 0;
}

/* Item variant descriptor, 33 bytes (recomp/NAMING-catalog.md section 7).
   Only the flags word is read here: 0x8000 stops the item walk. */
/* Item kind entry, 11 bytes: the variant table hangs at +0x05. */
/* Item record view (recomp/NAMING.md): class/kind/variant name its
   descriptor; the effect chain hangs at +0x14. */
extern unsigned char item_definition_data;
/* The per-class kind tables at image 0x44C67, four bytes an entry. */
#define action_kinds \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

/* RUN_TAG_ITEMS (MAJIK+0x73F3): runs the wanted tag over an item's effect
   chain and over the items chained behind it (flag bit 1), until a freed
   record or a descriptor whose 0x8000 flag says effects stop here. */
int run_tag_items(qmajik_item far *record,
                                int wanted_tag)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int tag_result;
    register int stop;

    if (record == 0)
        return 0;
    tag_result = 0;
    kind_entry = action_kinds[record->item_class] + record->kind;
    descriptor = kind_entry->variants + record->variant;
    stop = tag_result;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0)
        stop = 1;
    while (record != 0) {
        tag_result = any_effect_handles(record->effects, wanted_tag, record);
        if (record->flags == QMAJIK_RECORD_FREED)
            break;
        if (stop != 0)
            break;
        if ((record->flags & 1) == 0)
            break;
        record = record->next;
    }
    return tag_result;
}

/* Holder view: its own effect chain hangs at +0x08. */
struct effect_holder {
    struct effect_holder far *next;
    struct effect_holder far *previous;
    struct effect_node far *effects;
};

/* RUN_TAG_HOLDER (MAJIK+0x74BE): runs the wanted tag over a holder's own
   effect chain; the tag_result is discarded. */
int run_tag_holder(struct effect_holder far *owner, int wanted_tag)
{
    any_effect_handles(owner->effects, wanted_tag, owner);
    return 0;
}
