/* Random record placement loop recovered from MAJIK.EXE. */

extern int random_below(int limit);
extern int record_count_for_kind(int kind);
extern void far *create_random_record(int kind, int value, int minus_one,
                                      int class_value, int minus_one2,
                                      int minus_one3);
extern void place_random_record(int row, int column, void far *record);

int create_random_records(int class_value, int count, int row, int column)
{
    int value;
    void far *record;
    register int kind;
    register int index;

    if (count > 8)
        count = 1;

    for (index = 0; index < count; index++) {
        do {
            kind = random_below(8) - 1;
        } while (kind > 4 && kind != 7);

        value = random_below(record_count_for_kind(kind)) - 1;
        record = create_random_record(kind, value, -1, class_value, -1, -1);
        if (record == 0)
            index--;
        else
            place_random_record(row, column, record);
    }
    return 0;
}
