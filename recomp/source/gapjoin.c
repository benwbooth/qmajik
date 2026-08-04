/* Chain-splicing helpers for a record's two lists recovered from MAJIK.EXE. */

/* Bare record-header view: the doubly-linked chain words. */
struct chain_record {
    struct chain_record far *next;      /* +0x00 */
    struct chain_record far *previous;  /* +0x04 */
};

/*
 * Partial pool-record view of the holder: its effect chain hangs at +0x08
 * and its contents chain at +0x14 (recomp/NAMING.md record header).
 */
struct chain_holder {
    struct chain_holder far *next;      /* +0x00 */
    struct chain_holder far *previous;  /* +0x04 */
    struct chain_record far *effects;   /* +0x08: the holder's own effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
    struct chain_record far *contents;  /* +0x14: the list hanging beneath it */
};

/* Splice a chain in front of the holder's effect list (+0x08): walk to the
   chain's tail, hang the old list behind it, and let the chain head the
   list. */
int splice_first_unnamed_chain(struct chain_holder far *owner,
                               struct chain_record far *chain)
{
    struct chain_record far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->effects;
    if (owner->effects != 0)
        tail->next->previous = tail;
    owner->effects = chain;
    return 0;
}

/* The same splice against the holder's contents list (+0x14). */
int splice_second_unnamed_chain(struct chain_holder far *owner,
                                struct chain_record far *chain)
{
    struct chain_record far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->contents;
    if (owner->contents != 0)
        tail->next->previous = tail;
    owner->contents = chain;
    return 0;
}
