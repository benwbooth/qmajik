/* Four-record origin spawn helper recovered from MAJIK.EXE. */

extern void far *create_positioned_record(int group, int type,
                                          int first, int value,
                                          int second, int third);
extern void apply_position(int row, int column, void far *record);

int spawn_four_origin_records(int parameter)
{
    void far *record;
    register int value;

    value = parameter;
    record = create_positioned_record(9, 6, -1, value, -1, -1);
    apply_position(0, 0, record);
    record = create_positioned_record(9, 6, -1, value, -1, -1);
    apply_position(0, 0, record);
    record = create_positioned_record(9, 5, -1, value, -1, -1);
    apply_position(0, 0, record);
    record = create_positioned_record(9, 5, -1, value, -1, -1);
    apply_position(0, 0, record);
    return 0;
}
