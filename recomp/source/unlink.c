/* Intrusive actor-list range unlink recovered from MAJIK.EXE. */

struct unlink_node {
    struct unlink_node far *next;
    struct unlink_node far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
    unsigned char subtype;
    unsigned int flags;
    unsigned char kind;
    unsigned char category;
};

struct unlink_owner {
    char unused_00[0x18];
    struct unlink_node far *head;
    char unused_1c[0x0f];
    unsigned char row;
    unsigned char column;
};

struct unlink_definition {
    char unused_00[5];
    struct unlink_subdefinition far *subdefinitions;
    char unused_09[2];
};

struct unlink_subdefinition {
    char unused_00[0x1f];
    unsigned int flags;
};

extern unsigned char nd003a;
#define unlink_definition_groups \
    ((struct unlink_definition far * far *)(&nd003a + 16765U))
extern int visit_chained_owner_actions();

struct object_run_owner {
    char unused_00[0x10];
    int state;
    char unused_12[2];
    struct object_run_node far *head;
};

struct object_run_node {
    struct object_run_node far *next;
    struct object_run_node far *previous;
    char unused_08[4];
    unsigned int flags;
};

#ifdef QMAJIK_CHAIN_TRANSLATION_UNIT
extern void recycle_node_chain();
#define free_object_run recycle_node_chain
#else
extern void free_object_run(struct object_run_node far *node);
#endif

#ifndef QMAJIK_OMIT_OBJECT_RUN
int detach_and_free_object_run(struct object_run_owner far *owner,
                               struct object_run_node far *node)
{
    struct object_run_node far *first;

    if (owner == 0 || owner->state == 0x80)
        return 1;

    if (node != 0) {
        if (node->flags == 0x80)
            return 1;

        first = node;
        while (node != 0) {
            if ((node->flags & 1) == 0)
                break;
            node = node->next;
        }

        if (first->previous != 0)
            first->previous->next = node->next;
        if (node->next != 0)
            node->next->previous = first->previous;
        if (owner->head == first)
            owner->head = node->next;

        node->next = 0;
        first->previous = 0;
        free_object_run(first);
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_ACTOR_UNLINK
int unlink_actor_node(struct unlink_owner far *owner,
                      struct unlink_node far *node)
{
    struct unlink_node far *current;
    struct unlink_subdefinition far *subdefinition;
    struct unlink_definition far *definition;

    if (node != 0) {
        current = owner->head;
        while (current != 0 && current != node)
            current = current->next;

        if (current != 0) {
            current->row = owner->row;
            current->column = owner->column;
            visit_chained_owner_actions(node, 0x3f0);

            definition =
                &unlink_definition_groups[node->category][node->kind];
            subdefinition = &definition->subdefinitions[node->subtype];
            if ((subdefinition->flags & 0x8000) != 0) {
                while (current->next != 0) {
                    if ((current->next->flags & 0x10) == 0)
                        break;
                    do {
                        current = current->next;
                        current->row = owner->row;
                        current->column = owner->column;
                    } while ((current->flags & 1) != 0);
                }
            } else {
                while ((current->flags & 1) != 0) {
                    current = current->next;
                    current->row = owner->row;
                    current->column = owner->column;
                }
            }

            if (owner->head == node)
                owner->head = current->next;
            if (node->previous != 0)
                node->previous->next = current->next;
            if (current->next != 0)
                current->next->previous = node->previous;
            current->next = 0;
            node->previous = 0;
    return 0;
}

#undef unlink_definition_groups
    }
    return 1;
}
#endif
