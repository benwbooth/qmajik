/* Cell-list record removal and map invalidation recovered from MAJIK.EXE. */

struct cell_link {
    struct cell_link far *next;
    struct cell_link far *previous;
    char unused_08[4];
    unsigned int flags;
};

struct list_grid_cell {
    char unused_00[4];
    int list_index;
    int kind;
};

struct list_grid_row {
    struct list_grid_cell cells[50];
};

struct dirty_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct dirty_row {
    struct dirty_cell cells[50];
};

extern struct list_grid_row far *list_grid;
struct cell_link far * far *cell_lists;
extern struct dirty_row far *dirty_grid;
extern void release_chain_record(struct cell_link far *record);

int remove_cell_link(int row, int column, struct cell_link far *record)
{
    struct cell_link far *cursor;
    register int grid_row;
    register int grid_column;

    grid_column = column;
    grid_row = row;
    if (record != 0 && record->flags != 0x80) {
        cursor = record;
        while (cursor->next != 0 && (cursor->flags & 1) != 0)
            cursor = cursor->next;
        if (record->previous != 0)
            record->previous->next = cursor->next;
        if (cursor->next != 0)
            cursor->next->previous = record->previous;
        if (cell_lists[list_grid[grid_row].cells[grid_column].list_index] ==
            record) {
            cell_lists[list_grid[grid_row].cells[grid_column].list_index] =
                cursor->next;
            if (cursor->next == 0)
                list_grid[grid_row].cells[grid_column].list_index = 0;
        }
        cursor->next = 0;
        record->previous = 0;
        release_chain_record(record);
        dirty_grid[grid_row].cells[grid_column].flags |= 1;
    }
    return 1;
}
