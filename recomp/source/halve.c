/* Conditional record-halving action recovered from MAJIK.EXE. */

struct source_record {
    char unused_00[0x0a];
    unsigned char value;
    char unused_0b[5];
    int kind;
};

struct target_record {
    char unused_00[0x0c];
    int kind;
    char unused_0e[4];
    int amount;
};

extern int random_below(int limit);
extern void detach_target_record(struct source_record far *source,
                                 struct target_record far *target);
extern void handle_negative_source_value(struct source_record far *source,
                                         struct target_record far *target);

int halve_target_record(struct source_record far *source,
                        struct target_record far *target)
{
    int half;

    if (source->kind == 0x80)
        return 1;
    if (target->kind == 0x80)
        return 1;

    half = target->amount / 2;
    if (half <= 2) {
        detach_target_record(source, target);
        return 1;
    }

    target->amount = half;
    if (random_below(10) < 4)
        source->value -= (char)half;
    if (source->value < 0) {
        handle_negative_source_value(source, target);
        return 1;
    }
    return 0;
}
