#include "gstate.h"
/* Square creature removal and release recovered from MAJIK.EXE. */

/* Grid entry; only the creature-slot index is used. */
struct map_cell {
    char before_creature[2];            /* +0x00 floor-list table index */
    int creature;                       /* +0x02 creature-list table index */
    char rest_of_entry[4];              /* +0x04 record list and terrain */
};

typedef struct map_cell map_row[50];

/* Game-state block view; only the grid pointer at +0x108 is read. */
struct shared_map_state {
    char before_cells[0x108];           /* the game-state block head — unread here */
    map_row far *cells;                 /* +0x108 the grid pointer */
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
extern int release_creature_record(void far *object);

#ifdef QMAJIK_NATIVE_DATA_CELL
/* The creature-list table at 0x4_0ACE (catalog 9). */
#define object_table (*(void far * far * near *)((unsigned char near *)&nd002 + 14))
#else
static void far * far *object_table;
#endif

/* Remove and free the creature standing on a square: detach it from
   the square, unlink it from the creature list, and release its
   record back to the creature pool. */
int remove_creature_at(int row, int column)
{
    void far *object;

    if (CELL_OBJECT_SHARED_STATE.cells[row][column].creature != 0) {
        object = object_table[
            CELL_OBJECT_SHARED_STATE.cells[row][column].creature];
        prepare_cell_object(object);
        unlink_headed_node(object);
        release_creature_record(object);
    }
    return 0;
}
