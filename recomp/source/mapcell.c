#include "qapi.h"
#include "gstate.h"
/* Square chain teardown and terrain updates recovered from MAJIK.EXE. */

#ifndef QMAJIK_MAPCELL_COMMON
#define QMAJIK_MAPCELL_COMMON

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
struct object_slot {
    void far *object;
};

/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define map_object_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* Floor 0x4_0ACA, creature 0x4_0ACE, record 0x4_0AD2 list tables. */
#define object_slots (*(struct object_slot far * near *)((unsigned char near *)&cell_list_data_base + 10))
#define middle_slots (*(struct object_slot far * near *)((unsigned char near *)&cell_list_data_base + 14))
#define link_slots (*(struct object_slot far * near *)((unsigned char near *)&cell_list_data_base + 18))
#else
struct object_slot far *object_slots;
struct object_slot far *middle_slots;
struct object_slot far *link_slots;
#endif

int remove_cell_object(int row, int column);
#ifndef __clang__
extern int release_item_chain(void far *object);
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clear a square back to plain terrain (6), releasing any floor chain
   first; solid squares (2) keep their terrain word. */
int reset_square(int row, int column)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        map_object_grid[row].cells[column].terrain = 6;
    return 0;
}

/* Set a square's terrain word, releasing any floor chain first. */
int set_square_kind(int row, int column, int state)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].terrain = state;
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Release a square's floor chain back to the item/owner pool and free
   its floor-table slot. */
int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].floor_list != 0) {
        release_item_chain(
            object_slots[map_object_grid[row].cells[column].floor_list].object);
        object_slots[map_object_grid[row].cells[column].floor_list].object = 0;
        map_object_grid[row].cells[column].floor_list = 0;
    }
    return 0;
}
#endif

#ifndef __clang__
extern int free_record_chain();
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Recycle a square's record chain back to the pool and free its
   record-table slot. */
int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].record_list != 0) {
        free_record_chain(
            link_slots[map_object_grid[row].cells[column].record_list].object);
        link_slots[map_object_grid[row].cells[column].record_list].object = 0;
        map_object_grid[row].cells[column].record_list = 0;
    }
    return 0;
}
#endif
