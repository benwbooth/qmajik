struct action_node {
    struct action_node far *next;
    char unused[6];
    int handler;
    unsigned flags;
    int kind;
};

typedef int (far *action_node_handler)(void far *context,
                                       struct action_node far *node);

extern unsigned char type_data_tail;
#define action_node_handlers \
    ((action_node_handler far *)(&type_data_tail + 1584U))

int visit_action_nodes(struct action_node far *node, int wanted_kind,
                       void far *context)
{
    struct action_node far *next;
    struct action_node far *cursor;

    if (node == 0)
        return 0;
    while (node != 0) {
        next = node->next;
        cursor = next;
        while (cursor != 0 && (cursor->flags & 1) != 0)
            cursor = cursor->next;
        if (cursor != 0)
            cursor = cursor->next;
        if (node->kind == wanted_kind && node->handler != 0 &&
            action_node_handlers[node->handler](context, node) != 0)
            return 1;
        if (next != 0 && next->flags != 0x80)
            node = next;
        else
            node = cursor;
    }
    return 0;
}

struct action_attribute {
    char unused[31];
    unsigned flags;
};

struct action_kind {
    char unused[5];
    struct action_attribute far *attributes;
    char rest[2];
};

struct chained_action_owner {
    struct chained_action_owner far *next;
    char unused[11];
    unsigned char attribute_kind;
    unsigned state;
    unsigned char owner_kind;
    unsigned char owner_group;
    struct action_node far *actions;
};

extern unsigned char nd003a;
#define action_kinds \
    ((struct action_kind far * far *)(&nd003a + 16765U))

int visit_chained_owner_actions(struct chained_action_owner far *record,
                                int wanted_kind)
{
    struct action_attribute far *attribute;
    struct action_kind far *kind;
    register int answer;
    register int stop;

    if (record == 0)
        return 0;
    answer = 0;
    kind = action_kinds[record->owner_group] + record->owner_kind;
    attribute = kind->attributes + record->attribute_kind;
    stop = answer;
    if ((attribute->flags & 0x8000) != 0)
        stop = 1;
    while (record != 0) {
        answer = visit_action_nodes(record->actions, wanted_kind, record);
        if (record->state == 0x80)
            break;
        if (stop != 0)
            break;
        if ((record->state & 1) == 0)
            break;
        record = record->next;
    }
    return answer;
}

struct action_owner {
    char unused[8];
    struct action_node far *actions;
};

int visit_owner_actions(struct action_owner far *owner, int wanted_kind)
{
    visit_action_nodes(owner->actions, wanted_kind, owner);
    return 0;
}
