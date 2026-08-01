/* Touch-effect record construction recovered from MAJIK.EXE. */

struct word_record {
    struct word_record far *next;
    struct word_record far *previous;
    int value_4;
    int value_5;
    int active;
    int value_7;
    int value_8;
    int value_9;
};

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct source_record {
    char unused_00[0x12];
    int level;
};

extern struct word_record far *create_at_head_8(void far *owner,
                                                int value_4, int value_8,
                                                int value_9, int value_7,
                                                int value_5);
extern struct word_record far *create_word_record(int value_4, int value_8,
                                                   int value_9, int value_7,
                                                   int value_5);
extern int insert_node_after(struct word_record far *position,
                             struct word_record far *record);
extern int create_event_record(int kind, void far *first, void far *second,
                               void far *third, int delay, int value_12,
                               int value_26);
extern int animate_cell(unsigned char glyph, int row, int column);

int create_actor_touch_effect(struct actor_record far *actor,
                              struct source_record far *source)
{
    struct word_record far *child;
    struct word_record far *primary;

    primary = create_at_head_8(actor, 0xa5, 0, source->level,
                               0x405, 0x8e);
    primary->active = 1;

    child = create_word_record(0xa5, 0, 5, 0x40b, 0x83);
    insert_node_after(primary, child);

    create_event_record(0, actor, 0, primary, source->level * 10,
                        0x8e, 0);

    child = create_word_record(0xa5, 0, 1, 0x40e, 0);
    insert_node_after(primary, child);
    child->active = 1;

    child = create_word_record(0xa5, 0, source->level, 0x408, 0);
    insert_node_after(primary, child);
    child->active = 1;

    child = create_word_record(0xa5, 0, source->level / 3 + 1,
                               0x409, 0);
    insert_node_after(primary, child);

    animate_cell(0x2b, actor->row, actor->column);
    return 0;
}
