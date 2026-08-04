#include "gstate.h"
/* Square record-list unlink (no release) recovered from MAJIK.EXE. */

/* Pool-record view of a record on a square's record list. */
struct cell_link {
    struct cell_link far *next;         /* +0x00 chain link */
    struct cell_link far *previous;     /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind */
    unsigned int handler;               /* +0x0a handler-table index */
    unsigned flags;                     /* +0x0c bit 1 groups a record with the next */
};

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
struct list_grid_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    int creature;                       /* +0x02 creature-list table index */
    int record_list;                    /* +0x04 record-list table index */
    int terrain;                        /* +0x06 the position's kind word */
};

struct list_grid_row {
    struct list_grid_cell cells[50];
};

/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define list_grid \
    (*(struct list_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* The record-list table at 0x4_0AD2 (catalog 9). */
#define unlink_cell_lists (*(struct cell_link far * far * near *)((unsigned char near *)&nd002 + 18))
#else
struct cell_link far * far *unlink_cell_lists;
#endif

/* Unlink a record (and the bit-1-grouped records after it) from its
   square's record list, fixing the list-table slot and freeing it
   when the list empties; the same walk as remove_cell_link without
   the pool release or the screen mark. */
int unlink_cell_link(struct cell_link far *record, int row, int column)
{
    struct cell_link far *cursor;
    register int grid_row;
    register int grid_column;

    grid_column = column;
    grid_row = row;
    cursor = record;
    while (cursor != 0 && (cursor->flags & 1) != 0)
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
