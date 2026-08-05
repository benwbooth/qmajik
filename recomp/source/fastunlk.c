#include "qconst.h"
/* Unlink a complete run of fastened items from its containing list. */

/* Item record view (recomp/NAMING.md item family): the walk keys on the
   flag word at +0x10, whose 0x1 bit says the next item is fastened on. */
typedef struct fastened_item {
    struct fastened_item far *next;
    struct fastened_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned flags;             /* +0x10: 0x1 next item is fastened on */
} fastened_item;

/* Unlink an item together with its whole fastened run (the flag-0x1
   chain) from the list it sits in; the run itself stays connected. */
int unlink_fastened_item_run(fastened_item far *first_item)
{
    fastened_item far *last_item;

    last_item = first_item;
    while (last_item != 0) {
        if ((last_item->flags & QMAJIK_ITEM_CHAINED) == 0)
            break;
        last_item = last_item->next;
    }
    if (first_item->previous != 0)
        first_item->previous->next = last_item->next;
    if (last_item->next != 0)
        last_item->next->previous = first_item->previous;
    first_item->previous = 0;
    last_item->next = 0;
    return 0;
}
