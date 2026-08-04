/* Held-record keyed list removals recovered from MAJIK.EXE. */

/*
 * Holder-record view (see sweeps.c): after the shared header a holder
 * keeps a far pointer to what it holds — an item/owner record at
 * +0x12, a creature record at +0x16.
 */
struct keyed_link {
    struct keyed_link far *next;        /* +0x00 chain link */
    struct keyed_link far *previous;    /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind */
    unsigned int handler;               /* +0x0a handler-table index */
    unsigned int event_kind;            /* +0x0c what the event pump dispatches on */
    void far *held_record;              /* +0x0e slot used when a plain record is held */
    void far *held_item;                /* +0x12 the item/owner record it holds */
    void far *held_creature;            /* +0x16 the creature record it holds */
};

/* Take from the list the first holder whose held-creature pointer
   (+0x16) matches, unlinked but not freed; null when none does. */
struct keyed_link far *take_holder_of_creature(
    struct keyed_link far * far *head, void far *key)
{
    struct keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->held_creature == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}

/* Take from the list the first holder whose held-item pointer (+0x12)
   matches, unlinked but not freed; null when none does. */
struct keyed_link far *take_holder_of_item(
    struct keyed_link far * far *head, void far *key)
{
    struct keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->held_item == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}
