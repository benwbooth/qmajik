/* Far record-chain counter recovered from MAJIK.EXE. */

/*
 * Partial view of a pool record (see recomp/NAMING.md): the next
 * pointer sits first, so walking the chain is a plain dereference.
 */
struct counted_record {
    struct counted_record far *next;
};

/* Return how many records hang on the chain. No caller survives in the
   recovered source; the walk is kept because the original binary
   carries it. */
int count_unnamed_nodes(struct counted_record far *record)
{
    struct counted_record far *cursor;
    int count;

    count = 0;
    cursor = record;
    while (cursor != 0) {
        ++count;
        cursor = cursor->next;
    }
    return count;
}
