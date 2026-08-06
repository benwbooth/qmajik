#include "qapi.h"
#include "gstate.h"
#include "celldata.h"
/* Square creature removal and release recovered from MAJIK.EXE. */

#define prepare_cell_object(object)                            \
    detach_actor_from_cell((qmajik_actor far *)(object))

/* The creature-list table at 0x4_0ACE (catalog 9). */
#define object_table QMAJIK_CREATURE_LIST_TABLE(qmajik_actor)

/* Remove and free the creature standing on a square: detach it from
   the square, unlink it from the creature list, and release its
   record back to the creature pool. */
int remove_creature_at(int row, int column)
{
    qmajik_actor far *object;

    if (shared_game_state.grid[row][column].creature != 0) {
        object = object_table[
            shared_game_state.grid[row][column].creature];
        prepare_cell_object(object);
        unlink_headed_node(object);
        release_creature_record(object);
    }
    return 0;
}
