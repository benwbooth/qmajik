#ifndef QMAJIK_CMBTAPI_H
#define QMAJIK_CMBTAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for combat and collision. */
int apply_actor_impact();
int apply_actor_resource_drain();
int apply_age_displacement();
int apply_noxious_gas();
int apply_position_damage();
int apply_probabilistic_actor_damage();
int apply_range_gated_effect();
int apply_visible_impact();
int attach_scheduled_item_effect();
int clear_terrain_grid();
int count_effect_amount();
int create_definition_field();
int decay_creature_effect_magnitude QMAJIK_CALL_PARAMS((qmajik_actor far *owner, qmajik_effect_record far *node));
int decay_item_effect_magnitude QMAJIK_CALL_PARAMS((qmajik_item far *owner, qmajik_effect_record far *node));
int decay_position_record();
int generate_map_field();
int halve_target_record();
int map_has_opposite_open_neighbors QMAJIK_CALL_PARAMS((int row, int column));
int map_neighborhood_is_walled QMAJIK_CALL_PARAMS((int row, int column));
int mark_terrain_grid();
int move_selected_object();
int normalize_inner_map_state_eight QMAJIK_CALL_PARAMS((void));
int normalize_map_state_six QMAJIK_CALL_PARAMS((void));
int offset_position();
int pace_after_effects();
int prepend_contents_chain QMAJIK_CALL_PARAMS((qmajik_effect_container far *owner, qmajik_link_node far *chain));
int prepend_effect_chain QMAJIK_CALL_PARAMS((qmajik_effect_container far *owner, qmajik_link_node far *chain));
int process_collision_effect();
int process_target_interaction();
int refresh_empty_mapchar();
int refresh_object_cell();
int refresh_object_glyph();
int resolve_actor_collision();
int resolve_weapon_impact();
int start_item_flight QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *item, register int target_row, register int target_column));
int total_actor_effect();
int update_actor_revival();
int update_actor_smoke_damage();
int update_decaying_record();
int update_map_display_cell();
void far * remove_actor_record();

#endif
