#include "qapi.h"
#include "unlinkdf.h"

/* Detach a low-bit-chained run of records from its owner's contents
   list and free the run; freed owners and freed runs are left alone. */
int detach_and_free_object_run(object_run_owner far *owner,
                               object_run_node far *node)
{
    object_run_node far *run_head;

    if (owner == 0 || owner->strength == QMAJIK_RECORD_FREED)
        return 1;

    if (node != 0) {
        if (node->flags == QMAJIK_RECORD_FREED)
            return 1;

        run_head = node;
        while (node != 0) {
            if ((node->flags & 1) == 0)
                break;
            node = node->next;
        }

        if (run_head->previous != 0)
            run_head->previous->next = node->next;
        if (node->next != 0)
            node->next->previous = run_head->previous;
        if (owner->contents == (qmajik_pool_record far *)run_head)
            owner->contents = (qmajik_pool_record far *)node->next;

        node->next = 0;
        run_head->previous = 0;
        free_object_run(run_head);
    }
    return 0;
}
