#include "gstate.h"
/* Square chain teardown and terrain updates recovered from MAJIK.EXE. */

#ifndef QMAJIK_MAPCELL_COMMON
#define QMAJIK_MAPCELL_COMMON

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
struct map_object_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    int creature;                       /* +0x02 creature-list table index */
    int record_list;                    /* +0x04 record-list table index */
    int terrain;                        /* +0x06 the position's kind word */
};

struct map_object_row {
    struct map_object_cell cells[50];
};

struct object_slot {
    void far *object;
};

/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define map_object_grid \
    (*(struct map_object_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* Floor 0x4_0ACA, creature 0x4_0ACE, record 0x4_0AD2 list tables. */
#define object_slots (*(struct object_slot far * near *)((unsigned char near *)&nd002 + 10))
#define middle_slots (*(struct object_slot far * near *)((unsigned char near *)&nd002 + 14))
#define link_slots (*(struct object_slot far * near *)((unsigned char near *)&nd002 + 18))
#else
struct object_slot far *object_slots;
struct object_slot far *middle_slots;
struct object_slot far *link_slots;
#endif

int remove_cell_object(int row, int column);
extern int release_pooled_chain(void far *object);

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Clear a square back to plain terrain (6), releasing any floor chain
   first; solid squares (2) keep their terrain word. */
int mark_cell_six(int row, int column)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].terrain != 2)
        map_object_grid[row].cells[column].terrain = 6;
    return 0;
}

/* Set a square's terrain word, releasing any floor chain first. */
int set_cell_kind(int row, int column, int state)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].terrain = state;
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Release a square's floor chain back to the item/owner pool and free
   its floor-table slot. */
int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].floor_list != 0) {
        release_pooled_chain(
            object_slots[map_object_grid[row].cells[column].floor_list].object);
        object_slots[map_object_grid[row].cells[column].floor_list].object = 0;
        map_object_grid[row].cells[column].floor_list = 0;
    }
    return 0;
}
#endif

extern int recycle_node_chain();

#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
/* Recycle a square's record chain back to the pool and free its
   record-table slot. */
int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].record_list != 0) {
        recycle_node_chain(
            link_slots[map_object_grid[row].cells[column].record_list].object);
        link_slots[map_object_grid[row].cells[column].record_list].object = 0;
        map_object_grid[row].cells[column].record_list = 0;
    }
    return 0;
}
#endif
