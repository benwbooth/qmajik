/* Unnamed keyed-list removal recovered from MAJIK.EXE. */

struct unnamed_keyed_node {
    struct unnamed_keyed_node far *next;
    char unused_04[10];
    void far *key;
};

extern int far unlink_node_from_tail_order(
    struct unnamed_keyed_node far * far *head,
    struct unnamed_keyed_node far *record);

struct unnamed_keyed_node far *find_and_unlink_unnamed_node(
    struct unnamed_keyed_node far * far *head, void far *key)
{
    struct unnamed_keyed_node far *cursor;

    cursor = *head;
    while (cursor != 0) {
        if (cursor->key == key) {
            unlink_node_from_tail_order(head, cursor);
            return cursor;
        }
        cursor = cursor->next;
    }
    return 0;
}
