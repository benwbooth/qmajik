/* Slot-bundle and item-chain release recovered from MAJIK.EXE. */

extern void far *saved_bundles[100];
extern int saved_bundle_count;
extern char saved_bundle_overflow_message[];
/* Release a sixteen-slot equipment bundle: hand every equipped item
   chain back to the pool, then park the bundle on the saved-bundle
   stack for reuse ("fe1" when all 99 stack slots are taken). */
int release_pointer_bundle(void far * far *bundle)
{
    register int index;
    void far * far *cursor;

    if (bundle != 0) {
        cursor = bundle;
        for (index = 0; index < 16; ++index) {
            release_item_chain(*cursor);
            ++cursor;
        }
        if (saved_bundle_count < 99) {
            ++saved_bundle_count;
            saved_bundles[saved_bundle_count] = bundle;
        } else {
            report_cell_group_failure(saved_bundle_overflow_message);
        }
    }
    return 0;
}

/*
 * 24-byte item/owner record view of the release: the flags word at
 * +0x10 doubles as the released mark, and the effect chain at +0x14
 * is recycled as the record goes (catalog 2's owner-release).
 */
struct pooled_node {
    struct pooled_node far *next;       /* +0x00 chain link */
    struct pooled_node far *previous;   /* +0x04 backward link */
    char before_flags[8];               /* +0x08 level through variant — untouched here */
    int flags;                          /* +0x10 item flags; set to 0x80 = released */
    char before_effects[2];             /* +0x12 kind/class bytes — untouched here */
    void far *effects;                  /* +0x14 the record's effect chain */
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct pooled_node far *released_item_head;
int released_item_count;
#endif

/* Release a chain of 24-byte item/owner records: recycle each one's
   effect chain, mark it released (flags word 0x80) and push it onto
   the released-owner list at 0x5_157C (catalog 2).  A chain whose
   head is already marked is left alone. */
int release_item_chain(struct pooled_node far *node)
{
    struct pooled_node far *next;

    if (node->flags == 0x80)
        return 0;
    while (node != 0) {
        next = node->next;
        free_record_chain(node->effects);
        node->effects = 0;
        node->flags = 0x80;
        node->next = released_item_head;
        if (released_item_head != 0)
            released_item_head->previous = node;
        released_item_head = node;
        node->previous = 0;
        ++released_item_count;
        node = next;
    }
    return 0;
}
