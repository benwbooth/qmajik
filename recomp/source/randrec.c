#include "qapi.h"
/* Random record placement loop recovered from MAJIK.EXE. */


int drop_hoard(int class_value, int count, int row, int column)
{
    int variant_index;
    void far *record;
    register int kind;
    register int index;

    if (count > QMAJIK_HOARD_COLLAPSE_OVER)
        count = QMAJIK_HOARD_COLLAPSED_COUNT;

    for (index = 0; index < count; index++) {
        do {
            kind = random_below(QMAJIK_HOARD_CLASS_ROLL_FACES) - 1;
        } while (kind > QMAJIK_HOARD_COMMON_CLASS_MAXIMUM &&
                 kind != QMAJIK_HOARD_COIN_CLASS);

        variant_index = random_below(record_count_for_kind(kind)) - 1;
        record = create_random_record(
            kind, variant_index, QMAJIK_RANDOM_CHOICE, class_value,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE);
        if (record == 0)
            index--;
        else
            place_random_record(row, column, record);
    }
    return 0;
}
