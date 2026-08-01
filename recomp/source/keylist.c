/* Keyed intrusive-list removals recovered from MAJIK.EXE. */

struct keyed_link {
    struct keyed_link far *next;
    struct keyed_link far *previous;
    char unused[10];
    void far *key_18;
    void far *key_22;
};

extern int unlink_node_from_tail_order(struct keyed_link far * far *head,
                                       struct keyed_link far *record);

struct keyed_link far *take_node_by_key_22(
    struct keyed_link far * far *head, void far *key)
{
    struct keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->key_22 == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}

struct keyed_link far *take_node_by_key_18(
    struct keyed_link far * far *head, void far *key)
{
    struct keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->key_18 == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}
