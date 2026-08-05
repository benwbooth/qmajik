#include "qapi.h"
#include "gstate.h"
/* Square record-list unlink (no release) recovered from MAJIK.EXE. */

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define list_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* The record-list table at 0x4_0AD2 (catalog 9). */
#define unlink_cell_lists (*(qmajik_effect_record far * far * near *)((unsigned char near *)&cell_list_data_base + 18))
#else
qmajik_effect_record far * far *unlink_cell_lists;
#endif

/* Unlink a record (and the bit-1-grouped records after it) from its
   square's record list, fixing the list-table slot and freeing it
   when the list empties; the same walk as remove_cell_link without
   the pool release or the screen mark. */
int unlink_cell_link(qmajik_effect_record far *record, int row, int column)
{
    qmajik_effect_record far *cursor;
    register int grid_row;
    register int grid_column;

    grid_column = column;
    grid_row = row;
    cursor = record;
    while (cursor != 0 &&
           (cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
        cursor = cursor->next;
    if (record->previous != 0)
        record->previous->next = cursor->next;
    if (cursor->next != 0)
        cursor->next->previous = record->previous;
    if (unlink_cell_lists[list_grid[grid_row].cells[grid_column].record_list] == record) {
        unlink_cell_lists[list_grid[grid_row].cells[grid_column].record_list] =
            cursor->next;
        if (cursor->next == 0)
            list_grid[grid_row].cells[grid_column].record_list = 0;
    }
    cursor->next = 0;
    record->previous = 0;
    return 0;
}
