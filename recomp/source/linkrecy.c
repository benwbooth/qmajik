/* Recycle-chain object split from the recovered multi-module list helpers. */

struct recycle_node {
    struct recycle_node far *next;
    struct recycle_node far *previous;
    char unused[4];
    int status;
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct recycle_node far *recycle_head;
int recycle_count;
#endif

int recycle_node_chain(struct recycle_node far *node)
{
    struct recycle_node far *next;

    if (node->status == 0x80)
        return 0;

    while (node != 0) {
        next = node->next;
        node->status = 0x80;
        node->next = recycle_head;
        if (recycle_head != 0)
            recycle_head->previous = node;
        recycle_head = node;
        node->previous = 0;
        ++recycle_count;
        node = next;
    }
    return 0;
}
