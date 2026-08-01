/* Unnamed chain-splicing helpers recovered from MAJIK.EXE. */

struct unnamed_chain_node {
    struct unnamed_chain_node far *next;
    struct unnamed_chain_node far *previous;
};

struct unnamed_chain_owner {
    char unused_00[8];
    struct unnamed_chain_node far *first_chain;
    char unused_0c[8];
    struct unnamed_chain_node far *second_chain;
};

int splice_first_unnamed_chain(struct unnamed_chain_owner far *owner,
                               struct unnamed_chain_node far *chain)
{
    struct unnamed_chain_node far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->first_chain;
    if (owner->first_chain != 0)
        tail->next->previous = tail;
    owner->first_chain = chain;
    return 0;
}

int splice_second_unnamed_chain(struct unnamed_chain_owner far *owner,
                                struct unnamed_chain_node far *chain)
{
    struct unnamed_chain_node far *tail;

    tail = chain;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = owner->second_chain;
    if (owner->second_chain != 0)
        tail->next->previous = tail;
    owner->second_chain = chain;
    return 0;
}
