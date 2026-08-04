#include "gstate.h"
struct cell_link {
    struct cell_link far *next;
    struct cell_link far *previous;
    char unused[4];
    unsigned flags;
};

struct list_grid_cell {
    char unused[4];
    int list_index;
    int kind;
};

struct list_grid_row {
    struct list_grid_cell cells[50];
};

#define list_grid \
    (*(struct list_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
#define unlink_cell_lists (*(struct cell_link far * far * near *)((unsigned char near *)&nd002 + 18))
#else
struct cell_link far * far *unlink_cell_lists;
#endif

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
    if (unlink_cell_lists[list_grid[grid_row].cells[grid_column].list_index] == record) {
        unlink_cell_lists[list_grid[grid_row].cells[grid_column].list_index] =
            cursor->next;
        if (cursor->next == 0)
            list_grid[grid_row].cells[grid_column].list_index = 0;
    }
    cursor->next = 0;
    record->previous = 0;
    return 0;
}
