#include "qapi.h"
#include "records.h"
/* Prepend one effect to a record's doubly-linked effect chain. */

typedef qmajik_link_node inserted_effect;

typedef qmajik_effect_owner effect_chain_owner;

/* Prepend the node onto the owner's chain at +0x08, fixing the old
   head's back link. */
int prepend_effect_node(effect_chain_owner far *owner,
                        inserted_effect far *effect)
{
    effect->next = (inserted_effect far *)owner->effects;
    effect->previous = 0;
    if (owner->effects != 0)
        effect->next->previous = effect;
    owner->effects = (qmajik_effect_record far *)effect;
    return 0;
}
