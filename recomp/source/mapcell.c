#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square chain teardown and terrain updates recovered from MAJIK.EXE. */

#include "mapcell.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clear a square back to plain terrain (6), releasing any floor chain
   first; solid squares (2) keep their terrain word. */
int reset_square(int row, int column, int unused_level)
{
    if (object_slots[map_object_grid[row].cells[column].floor_list].object != 0)
        remove_cell_object(row, column);
    if (map_object_grid[row].cells[column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        map_object_grid[row].cells[column].terrain = 6;
    return 0;
}

/* Set a square's terrain word, releasing any floor chain first. */
int set_square_kind(int row, int column, int state, int unused_level)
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
