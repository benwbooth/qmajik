struct positioned_record {
    char unused[0x2b];
    unsigned char row;
    unsigned char column;
};

extern void apply_relative_position(int row_delta, int column_delta);

void apply_record_delta(struct positioned_record far *from,
                        struct positioned_record far *to)
{
    apply_relative_position((unsigned)to->row - (unsigned)from->row,
                            (unsigned)to->column - (unsigned)from->column);
}

struct target_detail {
    char unused[0x1a];
    unsigned char kind;
};

struct targeted_record {
    char unused[0x14];
    struct target_detail far *target;
};

extern int evaluate_target(struct targeted_record far *record,
                           int mask, int kind);

int evaluate_record_target(struct targeted_record far *record)
{
    register int answer;

    answer = record->target->kind;
    answer = evaluate_target(record, 0x410, answer);
    return answer;
}

struct value_record {
    char unused[0x12];
    int value;
};

extern void create_effect(void far *owner, int kind, int zero,
                          int value, int mask, int flags);

int create_record_effect(void far *owner,
                         struct value_record far *record)
{
    create_effect(owner, 0x3c, 0, record->value, 0x3ff, 0x80);
    return 0;
}

extern void far *current_record;
extern void apply_to_current_record(void far *record, int first, int second);

int apply_current_record_one(int unused_1, int unused_2,
                             int first, int second)
{
    apply_to_current_record(current_record, first, second);
    return 1;
}

int apply_current_record_two(int unused_1, int unused_2,
                             int first, int second)
{
    apply_to_current_record(current_record, first, second);
    return 1;
}

int apply_current_record_zero(int unused_1, int unused_2,
                              int first, int second)
{
    apply_to_current_record(current_record, first, second);
    return 0;
}

struct guarded_record {
    char unused[0x2d];
    unsigned char flags;
};

extern void add_guarded_effect(struct guarded_record far *record,
                               int kind, int zero, int value,
                               int mask, int field);

int apply_guarded_effect(struct guarded_record far *record,
                         struct value_record far *value)
{
    if ((record->flags & 0x80) != 0)
        return 1;
    add_guarded_effect(record, 0x8014, 0, value->value, 0x3fe, 0x2d);
    return 0;
}

struct allocated_words {
    int words[10];
};

extern struct allocated_words far *allocate_word_record(void);

struct allocated_words far *create_word_record(int value_4, int value_8,
                                                int value_9, int value_7,
                                                int value_5)
{
    struct allocated_words far *record;

    record = allocate_word_record();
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
