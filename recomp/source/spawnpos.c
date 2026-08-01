/* Positioned temporary-record creation recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

extern void select_record_mode(int mode);
extern void far *create_position_record(int kind, int zero,
                                        int class_value, int zero2, int zero3);
extern void apply_positioned_amount(void far *record, int amount,
                                    int row, int column);
extern void release_position_record(void far *record);

int create_actor_position_record(struct actor_record far *actor)
{
    void far *record;

    select_record_mode(0x10);
    record = create_position_record(0x8092, 0, 0x0f, 0, 0);
    apply_positioned_amount(record, 0x0c, actor->row, actor->column);
    release_position_record(record);
    return 0;
}
