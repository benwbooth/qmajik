#include "qapi.h"
/* Random record placement loop recovered from MAJIK.EXE. */


int drop_hoard(int class_value, int count, int row, int column)
{
    int variant_index;
    void far *record;
    register int kind;
    register int index;

    if (count > 8)
        count = 1;

    for (index = 0; index < count; index++) {
        do {
            kind = random_below(8) - 1;
        } while (kind > 4 && kind != 7);

        variant_index = random_below(record_count_for_kind(kind)) - 1;
        record = create_random_record(
            kind, variant_index, -1, class_value, -1, -1);
        if (record == 0)
            index--;
        else
            place_random_record(row, column, record);
    }
    return 0;
}
