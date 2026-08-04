#include "gstate.h"
/* Cell-indexed object update recovered from MAJIK.EXE. */

struct map_cell {
    char unused_00[2];
    int object_index;
    char unused_04[4];
};

typedef struct map_cell map_row[50];

struct shared_map_state {
    char unused_0000[0x108];
    map_row far *cells;
};

#ifdef QMAJIK_CELL_TRANSLATION_UNIT
#define CELL_OBJECT_SHARED_STATE                               \
    (*(struct shared_map_state far *)QMAJIK_GAME_DATA_BASE)
#define prepare_cell_object(object)                            \
    detach_actor_from_cell((struct map_actor far *)(object))
#else
extern struct shared_map_state shared_map_state;
#define CELL_OBJECT_SHARED_STATE shared_map_state
#endif
#ifndef QMAJIK_CELL_TRANSLATION_UNIT
extern void prepare_cell_object(void far *object);
#endif
extern int unlink_headed_node(void far *object);
extern int release_large_record(void far *object);

#ifdef QMAJIK_NATIVE_DATA_CELL
#define object_table (*(void far * far * near *)((unsigned char near *)&nd002 + 14))
#else
static void far * far *object_table;
#endif

int update_cell_object_at(int row, int column)
{
    void far *object;

    if (CELL_OBJECT_SHARED_STATE.cells[row][column].object_index != 0) {
        object = object_table[
            CELL_OBJECT_SHARED_STATE.cells[row][column].object_index];
        prepare_cell_object(object);
        unlink_headed_node(object);
        release_large_record(object);
    }
    return 0;
}
