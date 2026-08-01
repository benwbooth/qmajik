/* Three-record curse-effect construction recovered from MAJIK.EXE. */

struct source_record {
    char unused_00[0x12];
    int amount;
};

struct effect_record {
    char unused_00[0x0c];
    int flags;
};

extern struct effect_record far *create_owned_effect(
    void far *owner, int kind, int zero, int amount, int type,
    int class_value);
extern struct effect_record far *create_effect_record(
    int kind, int zero, int amount, int type, int zero2);
extern void link_effect_records(struct effect_record far *first,
                                struct effect_record far *second);

int create_curse_effects(void far *owner, struct source_record far *source)
{
    struct effect_record far *second;
    struct effect_record far *first;

    first = create_owned_effect(owner, 0x80, 0, source->amount, 0x3ec,
                                0x7d);
    first->flags = 1;
    second = create_effect_record(0x80, 0,
                                  source->amount * -1 / 5 - 1,
                                  0x406, 0);
    link_effect_records(first, second);
    second->flags = 1;
    first = create_effect_record(0x80, 0,
                                 source->amount * -5 / 5 - 1,
                                 0x410, 0);
    link_effect_records(second, first);
    return 0;
}
