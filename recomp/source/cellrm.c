/* Square record-list removal and map invalidation recovered from
   MAJIK.EXE; umbrella for the historical map-cell translation unit. */

/* Pool-record view of a record on a square's record list. */
struct cell_link {
    struct cell_link far *next;         /* +0x00 chain link */
    struct cell_link far *previous;     /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind */
    unsigned int handler;               /* +0x0a handler-table index */
    unsigned int flags;                 /* +0x0c 0x80 = already freed; bit 1 groups
                                           a record with the one after it */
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

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct dirty_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1 marks the square changed */
};

struct dirty_row {
    struct dirty_cell cells[50];
};

extern unsigned char gameinit_data_prefix;
static char cellrm_prefix[2] = {'b', 'd'};
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define list_grid \
    (*(struct list_grid_row far * far *)((unsigned char far *)&gameinit_data_prefix + 0xfe))
/* The record-list table at DS:0x12 (flat 0x4_0AD2, catalog 9);
   the constant-address cast is byte-load-bearing. */
#define record_lists (*(struct cell_link far * far * near *)0x12)
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define screen_grid \
    (*(struct dirty_row far * far *)((unsigned char far *)&gameinit_data_prefix + 0x131))
extern int recycle_node_chain();
#define release_chain_record recycle_node_chain

/* Unlink a record (and the bit-1-grouped records after it) from its
   square's record list, fix the list-table slot — freeing the slot
   when the list empties — release the span to the record pool, and
   mark the screen cell changed.  Already-freed records (flags word
   0x80) are left alone. */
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
        if (record_lists[list_grid[grid_row].cells[grid_column].record_list] ==
            record) {
            record_lists[list_grid[grid_row].cells[grid_column].record_list] =
                cursor->next;
            if (cursor->next == 0)
                list_grid[grid_row].cells[grid_column].record_list = 0;
        }
        cursor->next = 0;
        record->previous = 0;
        release_chain_record(record);
        screen_grid[grid_row].cells[grid_column].flags |= 1;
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
