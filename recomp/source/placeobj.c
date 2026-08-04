#include "gstate.h"
/* Map-object placement and random-position search recovered from MAJIK.EXE. */

/* Item-record view of the placed object (recomp/NAMING.md). */
struct object_node {
    struct object_node far *next;       /* +0x00 chain link */
    char before_row[9];                 /* +0x04 backward link, level, quality,
                                           appearance, grade */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
    char before_effects[5];             /* +0x0f variant, flags, kind, class */
    void far *effects;                  /* +0x14 the item's effect chain */
};

/* Grid entry; the floor-list index and the terrain word are used. */
struct map_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    char middle_of_entry[4];            /* +0x02 creature and record indices */
    int terrain;                        /* +0x06 the position's kind word */
};

typedef struct map_cell map_row[50];

/* Game-state block view; only the grid pointer at +0x108 is read. */
struct shared_map_state_record {
    char before_cells[0x108];           /* the game-state block head — unread here */
    map_row far *map_cells;             /* +0x108 the grid pointer */
};

#ifdef QMAJIK_CELL_TRANSLATION_UNIT
#define PLACE_SHARED_MAP_STATE                                 \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define add_object_to_cell(row, column, object)                 \
    add_object_chain_to_cell(                                   \
        (row), (column), (struct cell_node far *)(object))
#else
extern struct shared_map_state_record shared_map_state;
#define PLACE_SHARED_MAP_STATE shared_map_state
#endif
#ifdef QMAJIK_NATIVE_DATA_CELL
/* The floor-list table at 0x4_0ACA (catalog 9). */
#define place_object_table (*(struct object_node far * far * near *)((unsigned char near *)&nd002 + 10))
#else
struct object_node far * far *place_object_table;
#endif
extern int random_below(int limit);
extern int position_in_bounds(int row, int column);
extern void far *find_record_by_key_8();
#ifndef QMAJIK_CELL_TRANSLATION_UNIT
extern void add_object_to_cell(int row, int column,
                               struct object_node far *object);
#endif

/* Put an item down at the given square, or — when none is named —
   at a random in-bounds open-floor square (terrain 2) free of
   kind-0x45c (blocks-placement) floor items; stamps the item's
   square and attaches it to the floor list, which runs its arrival
   actions. */
int place_map_object(int row, int column,
                     struct object_node far *object)
{
    int selected_row;
    int selected_column;
    struct object_node far *cursor;
    register int occupied;

    if (object != 0) {
        if (row != 0 && column != 0) {
            selected_row = row;
            selected_column = column;
        } else {
            do {
                do {
                    do {
                        selected_row = random_below(99);
                        selected_column = random_below(49);
                        occupied = 0;
                    } while (position_in_bounds(selected_row,
                                                selected_column) == 0);
                } while (PLACE_SHARED_MAP_STATE
                             .map_cells[selected_row][selected_column]
                             .terrain != 2);

                if ((cursor = place_object_table[
                         PLACE_SHARED_MAP_STATE
                             .map_cells[selected_row][selected_column]
                             .floor_list]) != 0) {
                    while (cursor != 0) {
                        if (find_record_by_key_8(cursor->effects, 0x45c) != 0)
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
