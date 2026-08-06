#ifndef QMAJIK_CELLAPI_H
#define QMAJIK_CELLAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for map cells and spatial lists. */
int add_actor_to_cell();
int add_node_chain_to_cell();
int add_object_chain_to_cell();
int cell_accepts_object();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int clear_square_list_tables QMAJIK_CALL_PARAMS((void));
int detach_actor_from_cell();
int detach_object_chain();
int mark_square(int row, int column, int ignored_level);
int matching_cell_near_step QMAJIK_CALL_PARAMS((register int row, register int column, qmajik_direction direction, int kind));
int place_cell_payload(int row, int column, void far *payload);
int place_on_map();
int remove_cell_link QMAJIK_CALL_PARAMS((int row, int column, qmajik_effect_record far *record));
int remove_cell_object();
int remove_creature_at();
int remove_map_cell_link();
int reset_square(int row, int column, int unused_level);
int set_square_kind(int row, int column, int state, int unused_level);
int unlink_cell_link();

#endif
