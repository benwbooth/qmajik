#include "qapi.h"
#include "actors.h"
/* Remove holders whose referenced records have been released. */

/* Walk a holder list and unlink every holder whose held creature is
   gone (state 0x80) or whose held item or plain record has been
   released back to its pool (flags word 0x80). */
int remove_stale_holders(qmajik_holder_record far * far *head)
{
    qmajik_holder_record far *current;
    qmajik_holder_record far *next;
    register int remove;

    current = *head;
    while (current != 0) {
        next = current->next;
        remove = 0;
        if (current->held_creature != 0 &&
            (((qmajik_actor far *)current->held_creature)->state_flags &
             QMAJIK_CREATURE_GONE) != 0)
            remove = 1;
        if (current->held_item != 0 &&
            ((qmajik_item far *)current->held_item)->flags == QMAJIK_RECORD_FREED)
            remove = 1;
        if (current->held_record != 0 &&
            ((qmajik_effect_record far *)current->held_record)->flags ==
                QMAJIK_RECORD_FREED)
            remove = 1;
        if (remove)
            recycle_event(head, current);
        current = next;
    }
    return 0;
}
