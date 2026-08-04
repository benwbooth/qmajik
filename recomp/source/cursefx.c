/* Three-record curse-effect construction recovered from MAJIK.EXE. */

struct source_record {
    char unused_00[0x12];
    int amount;
};

struct effect_record {
    char unused_00[0x0c];
    int flags;
};

extern struct effect_record far *create_at_head_20(
    void far *owner, int kind, int zero, int amount, int type,
    int class_value);
extern void far *create_word_record();
extern int insert_node_after();

int create_curse_effects(void far *owner, struct source_record far *source)
{
    struct effect_record far *second;
    struct effect_record far *first;

    first = create_at_head_20(owner, 0x80, 0, source->amount, 0x3ec,
                              0x7d);
    first->flags = 1;
    second = (struct effect_record far *)create_word_record(
        0x80, 0, source->amount * -1 / 5 - 1, 0x406, 0);
    insert_node_after(first, second);
    second->flags = 1;
    first = (struct effect_record far *)create_word_record(
        0x80, 0, source->amount * -5 / 5 - 1, 0x410, 0);
    insert_node_after(second, first);
    return 0;
}
