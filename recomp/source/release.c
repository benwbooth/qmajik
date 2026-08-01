/* Pointer-bundle and pooled-chain release paths recovered from MAJIK.EXE. */

void far *saved_bundles[100];
int saved_bundle_count;
char saved_bundle_overflow_message[] = "saved bundle overflow";

extern void release_node_chain(void far *node);
extern void release_failure(char far *message);
extern void far *allocate_memory(unsigned bytes);

char pointer_bundle_allocation_message[] = "pointer bundle allocation failed";

void far * far *allocate_pointer_bundle(void)
{
    void far * far *result;
    void far * far *bundle;

    if (saved_bundle_count != 0) {
        result = (void far * far *)saved_bundles[saved_bundle_count];
        saved_bundles[saved_bundle_count] = 0;
        --saved_bundle_count;
    } else {
        if ((result = (void far * far *)allocate_memory(64)) == 0)
            release_failure(pointer_bundle_allocation_message);
    }
    bundle = result;
    bundle[0] = 0;
    bundle[1] = 0;
    bundle[2] = 0;
    bundle[3] = 0;
    bundle[4] = 0;
    bundle[5] = 0;
    bundle[6] = 0;
    bundle[7] = 0;
    bundle[8] = 0;
    bundle[9] = 0;
    bundle[10] = 0;
    bundle[11] = 0;
    bundle[12] = 0;
    bundle[13] = 0;
    bundle[14] = 0;
    bundle[15] = 0;
    return result;
}

int release_pointer_bundle(void far * far *bundle)
{
    register int index;
    void far * far *cursor;

    if (bundle != 0) {
        cursor = bundle;
        for (index = 0; index < 16; ++index) {
            release_node_chain(*cursor);
            ++cursor;
        }
        if (saved_bundle_count < 99) {
            ++saved_bundle_count;
            saved_bundles[saved_bundle_count] = bundle;
        } else {
            release_failure(saved_bundle_overflow_message);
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

struct pooled_node far *pooled_node_head;
int pooled_node_count;

extern void recycle_node_payload(void far *payload);

int release_pooled_chain(struct pooled_node far *node)
{
    struct pooled_node far *next;

    if (node->status == 0x80)
        return 0;
    while (node != 0) {
        next = node->next;
        recycle_node_payload(node->payload);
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
