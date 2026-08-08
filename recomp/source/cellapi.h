#ifndef QMAJIK_CELLAPI_H
#define QMAJIK_CELLAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for map cells and spatial lists. */
#include "leglen.h"
#include "legstr.h"
int add_actor_to_cell();
int add_node_chain_to_cell();
int add_object_chain_to_cell();
int cell_accepts_object();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_square_list_tables QMAJIK_CALL_PARAMS((void));
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
int detach_actor_from_cell();
int detach_object_chain();
int mark_square(int row, int column, int ignored_level);
int matching_cell_near_step QMAJIK_CALL_PARAMS((register int row, register int column, qmajik_direction direction, int kind));
int place_cell_payload(int row, int column, qmajik_actor far *payload);
int place_on_map();
int play_alternating_tones();
int play_tone_sweep();
int position_in_bounds();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int record_value_plus();
int remove_cell_link QMAJIK_CALL_PARAMS((int row, int column, qmajik_effect_record far *record));
int remove_cell_object();
int remove_creature_at();
int remove_map_cell_link();
int reset_square(int row, int column, int unused_level);
int roll_dice_total();
int set_square_kind(int row, int column, int state, int unused_level);
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int unlink_cell_link();
unsigned int pointer_flag_mask QMAJIK_CALL_PARAMS((qmajik_event_record far *record));

#endif
