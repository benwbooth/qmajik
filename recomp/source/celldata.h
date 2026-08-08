#ifndef QMAJIK_CELL_DATA_H
#define QMAJIK_CELL_DATA_H

#include "actors.h"

/* A map square's record slot may own an effect chain or an item-shaped field
   chain.  Both share the intrusive link prefix.  The union names the intended
   view at each use without byte arithmetic or pointer-table casts. */
typedef union qmajik_cell_record_table {
    qmajik_link_node far * far *links;
    qmajik_effect_record far * far *effects;
    qmajik_pool_record far * far *pool_records;
    qmajik_item far * far *items;
    void far * far *objects;
} qmajik_cell_record_table;

/* Canonical list-table roots.  These are ordinary C pointers on both targets:
   four-byte far pointers under Turbo C and native pointers on modern hosts. */
extern qmajik_item far * far *floor_item_lists;
extern qmajik_actor far * far *cell_actor_lists;
extern qmajik_cell_record_table cell_record_lists;

#endif
