/* Typed record allocation and head insertion recovered from MAJIK.EXE. */

#ifndef QMAJIK_OMIT_RECORD_HEADS
struct record_words {
    struct record_words far *next;
    struct record_words far *previous;
    int value_4;
    int value_5;
    char unused_12[2];
    int value_7;
    int value_8;
    int value_9;
};

struct record_owner {
    char unused_0[8];
    struct record_words far *head_8;
    char unused_12[8];
    struct record_words far *head_20;
};

extern struct record_words far *allocate_common_node(void);
extern int initialize_words(int far *record, int value_4, int value_8,
                            int value_9, int value_7, int value_5);

struct record_words far *create_at_head_8(struct record_owner far *owner,
                                          int value_4, int value_8,
                                          int value_9, int value_7,
                                          int value_5)
{
    struct record_words far *record;

    record = allocate_common_node();
    initialize_words((int far *)record, value_4, value_8, value_9,
                     value_7, value_5);
    record->next = owner->head_8;
    if (record->next != 0)
        record->next->previous = record;
    owner->head_8 = record;
    return record;
}

struct record_words far *create_at_head_20(struct record_owner far *owner,
                                           int value_4, int value_8,
                                           int value_9, int value_7,
                                           int value_5)
{
    struct record_words far *record;

    record = allocate_common_node();
    initialize_words((int far *)record, value_4, value_8, value_9,
                     value_7, value_5);
    record->next = owner->head_20;
    if (record->next != 0)
        record->next->previous = record;
    owner->head_20 = record;
    return record;
}
#endif

#ifndef QMAJIK_OMIT_VALUE_NODE
struct value_node {
    struct value_node far *next;
    struct value_node far *previous;
    int value_8;
    int value_10;
    int value_12;
    int value_14;
    int value_16;
    int value_18;
};

struct value_owner {
    char unused_0[20];
    struct value_node far *head_20;
};

extern struct value_node far *allocate_value_node(void);

void create_value_node(struct value_owner far *owner, int value_8,
                       int value_16, int value_18, int value_14,
                       int value_10)
{
    struct value_node far *record;

    record = allocate_value_node();
    record->value_8 = value_8;
    record->value_18 = value_18;
    record->value_14 = value_14;
    record->value_10 = value_10;
    record->value_16 = value_16;
    record->value_12 = 0;
    record->next = owner->head_20;
    record->previous = 0;
    if (record->next != 0)
        record->next->previous = record;
    owner->head_20 = record;
}
#endif
