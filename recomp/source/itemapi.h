#ifndef QMAJIK_ITEMAPI_H
#define QMAJIK_ITEMAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for item effects and hazards. */
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int add_scaled_charge();
int apply_actor_boost();
int apply_actor_effect();
int apply_definition_effect();
int apply_pit_trap();
int apply_potion_effect();
int apply_potion_to_held_item();
int apply_web_to_actor();
int clear_map_hazard();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int consume_eligible_effect();
int craft_item_attachment();
int create_actor_attachment QMAJIK_CALL_PARAMS((qmajik_actor far *actor, int kind));
int create_item_in_empty_cell();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int identify_item_by_level();
int mark_wall_cell();
int move_actor_along_line();
int process_charged_wand();
int projectile_fly_to_target();
int resolve_actor_cast();
int resolve_strike_damage();
int reveal_hidden_hazard();
int scan_actor_cell_objects QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int set_record_state();
int spawn_random_single_record();
int split_source_records();
int transfer_selected_item();
int trigger_cell_transition(long unused_transition_mode, int row, int column);
int unlink_inventory_node();
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_timed_effect();
int walk_mutating_effects();
int warn_about_fog();

#endif
