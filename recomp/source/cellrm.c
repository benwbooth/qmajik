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

extern unsigned char gameinit_data_prefix;
static char cellrm_prefix[2] = {'b', 'd'};
#define list_grid \
    (*(struct list_grid_row far * far *)((unsigned char far *)&gameinit_data_prefix + 0xfe))
#define cell_lists (*(struct cell_link far * far * near *)0x12)
#define dirty_grid \
    (*(struct dirty_row far * far *)((unsigned char far *)&gameinit_data_prefix + 0x131))
extern int recycle_node_chain();
#define release_chain_record recycle_node_chain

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

/* ---- second historical module half of C0AF50 ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Original map-cell insertion, removal, and placement translation unit. */

#define QMAJIK_NATIVE_DATA_CELL 1
#include "ND002A.C"
#define nd002 (*(struct nd002a_layout near *)((unsigned char near *)&nd002a - 6))

#define QMAJIK_CELL_TRANSLATION_UNIT

#include "celladd.c"
#include "actoradd.c"

#define value_record cell_leaf_value_record
#define map_cell cell_leaf_map_cell
#define map_row cell_leaf_map_row
#define flag_record cell_leaf_flag_record
#define QMAJIK_SEGMENT 0x0af5
#include "leaves.c"
#undef QMAJIK_SEGMENT
#undef flag_record
#undef map_row
#undef map_cell
#undef value_record

#define QMAJIK_PART 1
#include "mapcell.c"
#undef QMAJIK_PART

#define cell_link grid_cell_link
#define list_grid_cell grid_list_grid_cell
#define list_grid_row grid_list_grid_row
#include "listgrid.c"
#undef list_grid_row
#undef list_grid_cell
#undef cell_link

#define object_node detached_object_node
#include "objdet.c"
#undef object_node

#include "actdet.c"

#define QMAJIK_PART 2
#include "mapcell.c"
#undef QMAJIK_PART

#define map_cell updated_map_cell
#define map_row updated_map_row
#define object_table updated_object_table
#include "cellobj.c"
#undef object_table
#undef map_row
#undef map_cell

#define QMAJIK_PART 3
#include "mapcell.c"
#undef QMAJIK_PART

#include "adjacent.c"
#include "gapzero.c"

#define object_node path_object_node
#define map_cell path_map_cell
#define map_row path_map_row
#define shared_map_state_record path_shared_map_state_record
#define QMAJIK_PART 1
#include "cellpath.c"
#undef QMAJIK_PART
#define QMAJIK_PART 2
#include "cellpath.c"
#undef QMAJIK_PART
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node

#define object_node placed_object_node
#define map_cell placed_map_cell
#define map_row placed_map_row
#define shared_map_state_record placed_shared_map_state_record
#include "placeobj.c"
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node

#define object_node path_object_node
#define map_cell path_map_cell
#define map_row path_map_row
#define shared_map_state_record path_shared_map_state_record
#define QMAJIK_PART 3
#include "cellpath.c"
#undef QMAJIK_PART
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node
