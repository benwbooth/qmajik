#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Map-object placement and random-position search recovered from MAJIK.EXE. */

#define add_object_to_cell(row, column, object)                 \
    add_object_chain_to_cell(                                   \
        (row), (column), (struct cell_node far *)(object))
/* The floor-list table at 0x4_0ACA (catalog 9). */
#define place_object_table QMAJIK_FLOOR_LIST_TABLE(qmajik_item)

/* Put an item down at the given square, or — when none is named —
   at a random in-bounds open-floor square (terrain 2) free of
   kind-0x45c (blocks-placement) floor items; stamps the item's
   square and attaches it to the floor list, which runs its arrival
   actions. */
int place_on_map(int row, int column,
                 qmajik_item far *object)
{
    int selected_row;
    int selected_column;
    qmajik_item far *cursor;
    register int occupied;

    if (object != 0) {
        if (row != 0 && column != 0) {
            selected_row = row;
            selected_column = column;
        } else {
            do {
                do {
                    do {
                        selected_row = random_below(QMAJIK_INTERIOR_ROW_CHOICES);
                        selected_column = random_below(QMAJIK_INTERIOR_COLUMN_CHOICES);
                        occupied = 0;
                    } while (position_in_bounds(selected_row,
                                                selected_column) == 0);
                } while (shared_game_state
                             .grid[selected_row][selected_column]
                             .terrain != QMAJIK_TERRAIN_OCCUPIED);

                if ((cursor = place_object_table[
                         shared_game_state
                             .grid[selected_row][selected_column]
                             .floor_list]) != 0) {
                    while (cursor != 0) {
                        if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
                            occupied = 1;
                        cursor = cursor->next;
                    }
                }
            } while (occupied);
        }

        object->row = selected_row;
        object->column = selected_column;
        add_object_to_cell(selected_row, selected_column, object);
    }
    return 0;
}
