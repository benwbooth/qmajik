/* Unnamed halving and exhausted-chain cleanup recovered from MAJIK.EXE. */

struct unnamed_amount_node {
    struct unnamed_amount_node far *next;
    struct unnamed_amount_node far *previous;
    char unused_08[4];
    unsigned int flags;
    char unused_0e[4];
    int amount;
};

struct unnamed_amount_owner {
    char unused_00[16];
    unsigned int state;
};

struct unnamed_status_owner {
    char unused_00[45];
    unsigned char status_flags;
};

struct unnamed_related_link {
    struct unnamed_related_link far *next;
    struct unnamed_related_link far *previous;
    char unused_08[6];
    void far *key;
};

extern int far detach_and_free_object_run(
    struct unnamed_amount_owner far *owner,
    struct unnamed_amount_node far *node);
extern int far remove_actor_effect_chain(
    struct unnamed_status_owner far *owner,
    struct unnamed_amount_node far *node);
extern struct unnamed_related_link far * far
    find_and_unlink_unnamed_node();
extern int far unlink_wide_link(
    struct unnamed_related_link far * far *head,
    struct unnamed_related_link far *record);
extern struct unnamed_related_link far * far link_head;

int halve_unnamed_object_amount(struct unnamed_amount_owner far *owner,
                                struct unnamed_amount_node far *node)
{
    if (owner->state == 0x80 || node->flags == 0x80)
        return 1;
    node->amount = node->amount / 2;
    if (node->amount < 2) {
        detach_and_free_object_run(owner, node);
        return 1;
    }
    return 0;
}

int halve_unnamed_actor_amount(struct unnamed_status_owner far *owner,
                               struct unnamed_amount_node far *node)
{
    struct unnamed_related_link far *related;

    if ((owner->status_flags & 0x80) != 0 || node->flags == 0x80)
        return 1;
    node->amount = node->amount / 2;
    if (node->amount < 5) {
        remove_actor_effect_chain(owner, node);
        goto find_related;
unlink_related:
        unlink_wide_link(&link_head, related);
find_related:
        related = find_and_unlink_unnamed_node(node);
        if (related != 0)
            goto unlink_related;
        return 1;
    }
    return 0;
}
