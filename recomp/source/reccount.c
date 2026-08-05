#include "qapi.h"
/* Count the records in a far linked list. */

/*
 * Partial view of a pool record (see recomp/NAMING.md): the next
 * pointer sits first, so walking the chain is a plain dereference.
 */
typedef struct counted_record {
    struct counted_record far *next;
} counted_record;

/* Return how many records hang on the chain. No caller survives in the
   recovered source; the walk is kept because the original binary
   carries it. */
int count_record_chain(counted_record far *record)
{
    counted_record far *cursor;
    int count;

    count = 0;
    cursor = record;
    while (cursor != 0) {
        ++count;
        cursor = cursor->next;
    }
    return count;
}
