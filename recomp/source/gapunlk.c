/* Unnamed chained-node unlink helper recovered from MAJIK.EXE. */

/* Item record view (recomp/NAMING.md item family): the walk keys on the
   flag word at +0x10, whose 0x1 bit says the next item is fastened on. */
struct gapunlink_node {
    struct gapunlink_node far *next;
    struct gapunlink_node far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned flags;             /* +0x10: 0x1 next item is fastened on */
};

/* Unlink an item together with its whole fastened run (the flag-0x1
   chain) from the list it sits in; the run itself stays connected. */
int unlink_unnamed_chain(struct gapunlink_node far *node)
{
    struct gapunlink_node far *cursor;

    cursor = node;
    while (cursor != 0) {
        if ((cursor->flags & 1) == 0)
            break;
        cursor = cursor->next;
    }
    if (node->previous != 0)
        node->previous->next = cursor->next;
    if (cursor->next != 0)
        cursor->next->previous = node->previous;
    node->previous = 0;
    cursor->next = 0;
    return 0;
}
