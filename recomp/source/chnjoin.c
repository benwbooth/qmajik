#include "qapi.h"
#include "records.h"
/* Splice chains onto a record's effect and contents lists. */

typedef qmajik_link_node chain_record;

/*
 * Partial pool-record view of the holder: its effect chain hangs at +0x08
 * and its contents chain at +0x14 (recomp/NAMING.md record header).
 */
/* Splice a chain in front of the holder's effect list (+0x08): walk to the
   chain's tail, hang the old list behind it, and let the chain head the
   list. */
int prepend_effect_chain(qmajik_effect_container far *owner,
                         chain_record far *chain)
{
    chain_record far *tail;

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
int prepend_contents_chain(qmajik_effect_container far *owner,
                           chain_record far *chain)
{
    chain_record far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->contents;
    if (owner->contents != 0)
        tail->next->previous = tail;
    owner->contents = chain;
    return 0;
}
