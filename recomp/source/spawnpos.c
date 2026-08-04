/* Positioned temporary-record creation recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

extern int play_sound_effect(int mode);
extern void far *create_word_record();
extern int apply_bounded_area();
extern void recycle_node_chain(void far *record);

int create_actor_position_record(struct actor_record far *actor)
{
    void far *record;

    play_sound_effect(0x10);
    record = create_word_record(0x8092, 0, 0x0f, 0, 0);
    apply_bounded_area(record, 0x0c, actor->row, actor->column);
    recycle_node_chain(record);
    return 0;
}
