#include "qconst.h"
/* Remove holders whose referenced records have been released. */

/* Held plain record: the header flags word 0x80 marks it freed. */
struct held_pool_record {
    char before_flags[12];              /* +0x00 links and header words */
    unsigned int flags;                 /* +0x0c 0x80 = freed record */
};

/* Held 24-byte item/owner record: item flags 0x80 marks it released. */
struct held_item_record {
    char before_flags[16];              /* +0x00 links and item fields */
    unsigned int flags;                 /* +0x10 0x80 = released record */
};

/* Held creature record: state byte 0x80 marks it no longer there. */
struct held_creature_record {
    char before_state_flags[45];        /* +0x00 the rest of the creature record */
    unsigned char state_flags;          /* +0x2d 0x80 = no longer there */
};

/*
 * Holder-record view carrying all three held-record slots (see
 * sweeps.c): a plain record at +0x0e, an item/owner record at +0x12,
 * a creature record at +0x16.
 */
struct event_holder {
    struct event_holder far *next;             /* +0x00 chain link */
    struct event_holder far *previous;         /* +0x04 backward link */
    char header_rest[6];                            /* +0x08 kind, handler, event kind */
    struct held_pool_record far *held_record;       /* +0x0e */
    struct held_item_record far *held_item;          /* +0x12 */
    struct held_creature_record far *held_creature; /* +0x16 */
};

/* Walk a holder list and unlink every holder whose held creature is
   gone (state 0x80) or whose held item or plain record has been
   released back to its pool (flags word 0x80). */
int remove_stale_holders(struct event_holder far * far *head)
{
    struct event_holder far *current;
    struct event_holder far *next;
    register int remove;

    current = *head;
    while (current != 0) {
        next = current->next;
        remove = 0;
        if (current->held_creature != 0 &&
            (current->held_creature->state_flags & QMAJIK_CREATURE_GONE) != 0)
            remove = 1;
        if (current->held_item != 0 && current->held_item->flags == QMAJIK_RECORD_FREED)
            remove = 1;
        if (current->held_record != 0 && current->held_record->flags == QMAJIK_RECORD_FREED)
            remove = 1;
        if (remove)
            recycle_event(head, current);
        current = next;
    }
    return 0;
}
