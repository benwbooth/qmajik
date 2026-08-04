#include "gstate.h"
/* Map-cell object removal and state updates recovered from MAJIK.EXE. */

#ifndef QMAJIK_MAPCELL_COMMON
#define QMAJIK_MAPCELL_COMMON

struct map_object_cell {
    int object_index;
    int middle_index;
    int link_index;
    int state;
};

struct map_object_row {
    struct map_object_cell cells[50];
};

struct object_slot {
    void far *object;
};

#define map_object_grid \
    (*(struct map_object_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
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
int mark_cell_six(int row, int column)
{
    if (object_slots[map_object_grid[row].cells[column].object_index].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].state != 2)
        map_object_grid[row].cells[column].state = 6;
    return 0;
}

int set_cell_kind(int row, int column, int state)
{
    if (object_slots[map_object_grid[row].cells[column].object_index].object != 0)
        remove_cell_object(row, column);
    map_object_grid[row].cells[column].state = state;
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int remove_cell_object(int row, int column)
{
    if (map_object_grid[row].cells[column].object_index != 0) {
        release_pooled_chain(
            object_slots[map_object_grid[row].cells[column].object_index].object);
        object_slots[map_object_grid[row].cells[column].object_index].object = 0;
        map_object_grid[row].cells[column].object_index = 0;
    }
    return 0;
}
#endif

extern int recycle_node_chain();

#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
int remove_map_cell_link(int row, int column)
{
    if (map_object_grid[row].cells[column].link_index != 0) {
        recycle_node_chain(
            link_slots[map_object_grid[row].cells[column].link_index].object);
        link_slots[map_object_grid[row].cells[column].link_index].object = 0;
        map_object_grid[row].cells[column].link_index = 0;
    }
    return 0;
}
#endif
