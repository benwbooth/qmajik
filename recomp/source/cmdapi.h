#ifndef QMAJIK_CMDAPI_H
#define QMAJIK_CMDAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for player commands. */
int action_n_name_item();
int action_n_name_monster();
int add_high_level_value();
int add_low_level_value();
int apply_entity_pending_command();
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int bash_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int cast_spell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int choose_actor_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int close_special_object();
int disarm_trap QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int dispatch_item_action(qmajik_actor far *actor,
                         qmajik_pool_record far *item);
int eat_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int examine_map_cell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int intercept_damage_with_shield();
int jump_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int kick_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int name_target QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int open_locked_object();
int operate_adjacent_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int pick_up_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int resolve_item_impact();
int search_surroundings QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int show_if_selected_record();
int throw_actor_item();
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
qmajik_item far * list_pack_spellbooks();
qmajik_item far * list_spellbook_pages();

#endif
