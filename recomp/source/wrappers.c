#include "gstate.h"
struct positioned_record {
    char unused[0x2b];
    unsigned char row;
    unsigned char column;
};

extern int direction_from_delta();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2844
void apply_record_delta(struct positioned_record far *from,
                        struct positioned_record far *to)
{
    direction_from_delta((unsigned)to->row - (unsigned)from->row,
                         (unsigned)to->column - (unsigned)from->column);
}
#endif

struct allocated_words {
    int words[10];
};

extern void far *allocate_common_node();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
void far *create_word_record(value_4, value_8, value_9, value_7, value_5)
int value_4;
int value_8;
int value_9;
int value_7;
int value_5;
{
    struct allocated_words far *record;

    record = allocate_common_node();
    record->words[4] = value_4;
    record->words[8] = value_8;
    record->words[9] = value_9;
    record->words[7] = value_7;
    record->words[5] = value_5;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

struct target_detail {
    char unused[0x1a];
    unsigned char kind;
};

struct targeted_record {
    char unused[0x14];
    struct target_detail far *target;
};

extern int total_actor_effect();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x34f9
int evaluate_record_target(struct targeted_record far *record)
{
    register int answer;

    answer = record->target->kind;
    answer = total_actor_effect(record, 0x410, answer);
    return answer;
}
#endif

struct value_record {
    char unused[0x12];
    int value;
};

extern void far *add_actor_record();
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
extern void dispatch_item_action(void far *record, int first, int second);
#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int create_record_effect(void far *owner,
                         struct value_record far *record)
{
    add_actor_record(owner, 0x3c, 0, record->value, 0x3ff, 0x80);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
int apply_current_record_one(int unused_1, int unused_2,
                             int first, int second)
{
    dispatch_item_action(*(void far **)(QMAJIK_GAME_DATA_BASE + 309U),
                         first, second);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
extern void dispatch_item_action(void far *record, int first, int second);

int apply_current_record_two(int unused_1, int unused_2,
                             int first, int second)
{
    dispatch_item_action(*(void far **)(QMAJIK_GAME_DATA_BASE + 309U),
                         first, second);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2f51
#define current_record \
    (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 309U))
extern void dispatch_item_action(void far *record, int first, int second);
int apply_current_record_zero(int unused_1, int unused_2,
                              int first, int second)
{
    dispatch_item_action(current_record, first, second);
    return 0;
}
#undef current_record
#endif

struct guarded_record {
    char unused[0x2d];
    unsigned char flags;
};

extern void far * create_at_head_8();

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2bd6
int apply_guarded_effect(struct guarded_record far *record,
                         struct value_record far *value)
{
    if ((record->flags & 0x80) != 0)
        return 1;
    create_at_head_8(record, 0x8014, 0, value->value, 0x3fe, 0x2d);
    return 0;
}
#endif
