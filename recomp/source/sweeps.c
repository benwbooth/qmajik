/* Unreferenced intrusive-list reclamation recovered from MAJIK.EXE. */

struct sweep_node {
    struct sweep_node far *next;
    struct sweep_node far *previous;
};

struct owner_reference_14 {
    struct owner_reference_14 far *next;
    char unused[10];
    struct sweep_node far *reference;
};

struct owner_reference_18 {
    struct owner_reference_18 far *next;
    char unused[14];
    struct sweep_node far *reference;
};

struct owner_reference_22 {
    struct owner_reference_22 far *next;
    char unused[18];
    struct sweep_node far *reference;
};

extern struct owner_reference_14 far *related_head;
extern struct owner_reference_18 far *related_head_18;
extern struct owner_reference_22 far *related_head_22;

struct sweep_node far *sweep_head_22;
int sweep_count_22;
struct sweep_node far *recycle_head_22;
int recycle_count_22;
struct sweep_node far *sweep_head_18;
int sweep_count_18;
struct sweep_node far *recycle_head_18;
int recycle_count_18;
struct sweep_node far *sweep_head_26;
int sweep_count_26;
struct sweep_node far *recycle_head_26;
int recycle_count_26;

int sweep_unreferenced_ref22(void)
{
    register int referenced;
    struct sweep_node far *node;
    struct sweep_node far *next;
    struct owner_reference_22 far *owner;

    node = sweep_head_26;
    while (node != 0) {
        next = node->next;
        owner = related_head_22;
        referenced = 0;
        while (owner != 0) {
            if (owner->reference == node) {
                referenced = 1;
                break;
            }
            owner = owner->next;
        }
        if (!referenced) {
            if (node == sweep_head_26) {
                sweep_head_26 = node->next;
                if (sweep_head_26 != 0)
                    sweep_head_26->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --sweep_count_26;
            node->next = recycle_head_26;
            if (recycle_head_26 != 0)
                recycle_head_26->previous = node;
            recycle_head_26 = node;
            ++recycle_count_26;
        }
        node = next;
    }
    return 0;
}

int sweep_unreferenced_ref18(void)
{
    register int referenced;
    struct sweep_node far *node;
    struct sweep_node far *next;
    struct owner_reference_18 far *owner;

    node = sweep_head_18;
    while (node != 0) {
        next = node->next;
        owner = related_head_18;
        referenced = 0;
        while (owner != 0) {
            if (owner->reference == node) {
                referenced = 1;
                break;
            }
            owner = owner->next;
        }
        if (!referenced) {
            if (node == sweep_head_18) {
                sweep_head_18 = node->next;
                if (sweep_head_18 != 0)
                    sweep_head_18->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --sweep_count_18;
            node->next = recycle_head_18;
            if (recycle_head_18 != 0)
                recycle_head_18->previous = node;
            recycle_head_18 = node;
            ++recycle_count_18;
        }
        node = next;
    }
    return 0;
}

int sweep_unreferenced_ref14(void)
{
    register int referenced;
    struct sweep_node far *node;
    struct sweep_node far *next;
    struct owner_reference_14 far *owner;

    node = sweep_head_22;
    while (node != 0) {
        next = node->next;
        owner = related_head;
        referenced = 0;
        while (owner != 0) {
            if (owner->reference == node) {
                referenced = 1;
                break;
            }
            owner = owner->next;
        }
        if (!referenced) {
            if (node == sweep_head_22) {
                sweep_head_22 = node->next;
                if (sweep_head_22 != 0)
                    sweep_head_22->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --sweep_count_22;
            node->next = recycle_head_22;
            if (recycle_head_22 != 0)
                recycle_head_22->previous = node;
            recycle_head_22 = node;
            ++recycle_count_22;
        }
        node = next;
    }
    return 0;
}

struct reference_source;

struct reference_source_slot {
    struct reference_source far *source;
};

extern struct reference_source_slot far reference_source_table[];

int collect_record_references(struct owner_reference_14 far * far *head,
                              struct owner_reference_14 far * far *collected,
                              struct reference_source far *source);
int unlink_related_record(struct owner_reference_14 far * far *head,
                          struct owner_reference_14 far *record);

int rebuild_related_references(void)
{
    register int index;
    struct reference_source far *source;
    struct owner_reference_14 far *cursor;
    struct owner_reference_14 far *next;
    struct owner_reference_14 far *collected;

    index = 0;
    collected = 0;
    goto source_condition;
source_body:
    collect_record_references(&related_head, &collected, source);
source_condition:
    source = reference_source_table[index].source;
    ++index;
    if (source != 0)
        goto source_body;

    cursor = related_head;
    while (cursor != 0) {
        next = cursor->next;
        unlink_related_record(&related_head, cursor);
        cursor = next;
    }
    related_head = collected;

    sweep_unreferenced_ref22();
    sweep_unreferenced_ref18();
    sweep_unreferenced_ref14();
    return 0;
}
