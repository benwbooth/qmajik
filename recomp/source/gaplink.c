/* Held-record keyed list removal recovered from MAJIK.EXE. */

/*
 * Holder-record view (see sweeps.c): only the forward link and the
 * held plain-record pointer at +0x0e matter to this walk.
 */
struct unnamed_keyed_node {
    struct unnamed_keyed_node far *next;    /* +0x00 chain link */
    char header_rest[10];                   /* +0x04 backward link and header words */
    void far *held_record;                  /* +0x0e the plain record it holds */
};

/* Take from the list the first holder whose held-record pointer
   (+0x0e) matches, unlinked but not freed; null when none does. */
struct unnamed_keyed_node far *find_and_unlink_unnamed_node(
    struct unnamed_keyed_node far * far *head, void far *key)
{
    struct unnamed_keyed_node far *cursor;

    cursor = *head;
    while (cursor != 0) {
        if (cursor->held_record == key) {
            unlink_node_from_tail_order(head, cursor);
            return cursor;
        }
        cursor = cursor->next;
    }
    return 0;
}
