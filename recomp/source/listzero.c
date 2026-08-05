#include "qapi.h"
#include "qconst.h"
/* Clear the three per-square record-list lookup tables. */

#ifdef QMAJIK_NATIVE_DATA_CELL
/* The three per-square list tables (catalog 9): record lists at
   0x4_0AD2 (1000 slots), floor lists at 0x4_0ACA (300 slots),
   creature lists at 0x4_0ACE (65 slots). */
#define square_record_lists \
    (*(void far * far * near *)((unsigned char near *)&cell_list_data_base + 18))
#define square_floor_lists \
    (*(void far * far * near *)((unsigned char near *)&cell_list_data_base + 10))
#define square_creature_lists \
    (*(void far * far * near *)((unsigned char near *)&cell_list_data_base + 14))
#else
void far * far *square_record_lists;
void far * far *square_floor_lists;
void far * far *square_creature_lists;
#endif

/* Null every slot of the record-, floor- and creature-list tables. */
int clear_square_list_tables(void)
{
    int index;

    for (index = 0; index < QMAJIK_RECORD_LIST_TABLE_CAPACITY; ++index) {
        square_record_lists[index] = 0;
    }
    for (index = 0; index < QMAJIK_FLOOR_LIST_TABLE_CAPACITY; ++index) {
        square_floor_lists[index] = 0;
    }
    for (index = 0; index < QMAJIK_CREATURE_LIST_TABLE_CAPACITY; ++index) {
        square_creature_lists[index] = 0;
    }
    return 0;
}
