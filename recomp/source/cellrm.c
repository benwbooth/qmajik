#include "qapi.h"
#include "maptypes.h"
#include "records.h"
#include "qconst.h"
/* Square record-list removal and map invalidation recovered from
   MAJIK.EXE; umbrella for the historical map-cell translation unit. */

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
/* Screen/terrain grid cell: glyph plus change/seen bits. */
extern unsigned char gameinit_data_prefix;
static char cellrm_prefix[2] = {'b', 'd'};
enum cell_removal_data_offset {
    CELL_REMOVAL_GRID_POINTER_OFFSET = 254,
    CELL_REMOVAL_RECORD_LIST_NEAR_ADDRESS = 18,
    CELL_REMOVAL_SCREEN_GRID_POINTER_OFFSET = 305
};
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define list_grid \
    (*(qmajik_map_grid_row far * far *) \
        ((unsigned char far *)&gameinit_data_prefix + \
         CELL_REMOVAL_GRID_POINTER_OFFSET))
/* The record-list table at DS:0x12 (flat 0x4_0AD2, catalog 9);
   the constant-address cast is byte-load-bearing. */
#define record_lists \
    (*(qmajik_effect_record far * far * near *) \
        CELL_REMOVAL_RECORD_LIST_NEAR_ADDRESS)
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define screen_grid \
    (*(qmajik_display_grid_row far * far *) \
        ((unsigned char far *)&gameinit_data_prefix + \
         CELL_REMOVAL_SCREEN_GRID_POINTER_OFFSET))
#ifndef __clang__
extern int free_record_chain();
#endif
#define release_chain_record free_record_chain

/* Unlink a record (and the bit-1-grouped records after it) from its
   square's record list, fix the list-table slot — freeing the slot
   when the list empties — release the span to the record pool, and
   mark the screen cell changed.  Already-freed records (flags word
   0x80) are left alone. */
int remove_cell_link(int row, int column, qmajik_effect_record far *record)
{
    qmajik_effect_record far *cursor;
    register int grid_row;
    register int grid_column;

    grid_column = column;
    grid_row = row;
    if (record != 0 && record->flags != QMAJIK_RECORD_FREED) {
        cursor = record;
        while (cursor->next != 0 &&
               (cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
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
        screen_grid[grid_row].cells[grid_column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }
    return 1;
}

/* ---- second historical module half of C0AF50 ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Original map-cell insertion, removal, and placement translation unit. */

#define QMAJIK_NATIVE_DATA_CELL 1
#include "CELLDATA.C"
#define cell_list_data_base (*(struct cell_list_data_layout near *)((unsigned char near *)&cell_list_data - 6))

#define QMAJIK_CELL_TRANSLATION_UNIT

#include "celladd.c"
#include "actoradd.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_CELL_LISTS
#include "coreutil.c"
#undef QMAJIK_SEGMENT

#define QMAJIK_PART QMAJIK_PART_PRIMARY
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

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "mapcell.c"
#undef QMAJIK_PART

#define map_cell updated_map_cell
#define map_row updated_map_row
#define object_table updated_object_table
#include "cellobj.c"
#undef object_table
#undef map_row
#undef map_cell

#define QMAJIK_PART QMAJIK_PART_TERTIARY
#include "mapcell.c"
#undef QMAJIK_PART

#include "adjacent.c"
#include "listzero.c"

#define object_node path_object_node
#define map_cell path_map_cell
#define map_row path_map_row
#define shared_map_state_record path_shared_map_state_record
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "cellpath.c"
#undef QMAJIK_PART
#define QMAJIK_PART QMAJIK_PART_SECONDARY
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
#define QMAJIK_PART QMAJIK_PART_TERTIARY
#include "cellpath.c"
#undef QMAJIK_PART
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef object_node
