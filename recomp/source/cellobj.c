#include "qapi.h"
#include "gstate.h"
/* Square creature removal and release recovered from MAJIK.EXE. */

#ifdef QMAJIK_CELL_TRANSLATION_UNIT
#define prepare_cell_object(object)                            \
    detach_actor_from_cell((qmajik_actor far *)(object))
#endif
#ifndef QMAJIK_CELL_TRANSLATION_UNIT
#ifndef __clang__
extern void prepare_cell_object(void far *object);
#endif
#endif
#ifndef __clang__
extern int unlink_headed_node(void far *object);
#endif
#ifndef __clang__
extern int release_creature_record(void far *object);
#endif

#ifdef QMAJIK_NATIVE_DATA_CELL
/* The creature-list table at 0x4_0ACE (catalog 9). */
#define object_table \
    (*(qmajik_actor far * far * near *) \
         ((unsigned char near *)&cell_list_data_base + 14))
#else
static qmajik_actor far * far *object_table;
#endif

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
