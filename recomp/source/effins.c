/* Prepend one effect to a record's doubly-linked effect chain. */

typedef struct inserted_effect {
    struct inserted_effect far *next;
    struct inserted_effect far *previous;
} inserted_effect;

/* Record head of the owner; the chain hangs at +0x08 (the effect-list
   slot every pool record shares). */
typedef struct effect_chain_owner {
    struct effect_chain_owner far *next;     /* +0x00: pool-record chain */
    struct effect_chain_owner far *previous; /* +0x04 */
    inserted_effect far *effects;            /* +0x08: owned effect chain */
} effect_chain_owner;

/* Prepend the node onto the owner's chain at +0x08, fixing the old
   head's back link. */
int prepend_effect_node(effect_chain_owner far *owner,
                        inserted_effect far *effect)
{
    effect->next = owner->effects;
    effect->previous = 0;
    if (owner->effects != 0)
        effect->next->previous = effect;
    owner->effects = effect;
    return 0;
}
