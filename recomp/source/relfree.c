/* Pointer-bundle and pooled-chain release object split from the catch-all. */

extern void far *saved_bundles[100];
extern int saved_bundle_count;
extern char saved_bundle_overflow_message[];
int release_pointer_bundle(void far * far *bundle)
{
    register int index;
    void far * far *cursor;

    if (bundle != 0) {
        cursor = bundle;
        for (index = 0; index < 16; ++index) {
            release_pooled_chain(*cursor);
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

struct pooled_node {
    struct pooled_node far *next;
    struct pooled_node far *previous;
    char unused_8[8];
    int status;
    char unused_18[2];
    void far *payload;
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct pooled_node far *pooled_node_head;
int pooled_node_count;
#endif

int release_pooled_chain(struct pooled_node far *node)
{
    struct pooled_node far *next;

    if (node->status == 0x80)
        return 0;
    while (node != 0) {
        next = node->next;
        recycle_node_chain(node->payload);
        node->payload = 0;
        node->status = 0x80;
        node->next = pooled_node_head;
        if (pooled_node_head != 0)
            pooled_node_head->previous = node;
        pooled_node_head = node;
        node->previous = 0;
        ++pooled_node_count;
        node = next;
    }
    return 0;
}
