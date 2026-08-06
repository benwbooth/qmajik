#ifndef QMAJIK_EFFAPI_H
#define QMAJIK_EFFAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for status-effect records. */
int add_cell_light();
int apply_action_at_position(qmajik_item far *position, qmajik_effect_record far *source);
int apply_actor_curse();
int apply_actor_linked_effects();
int apply_blessing();
int apply_cell_silence();
int apply_definition_spell();
int apply_fear();
int apply_fleeing_if_vulnerable();
int apply_healing_or_pain();
int apply_light();
int apply_poison();
int apply_poison_damage(qmajik_actor far *owner, qmajik_effect_record far *source);
int apply_protection();
int apply_random_intoxication();
int apply_rank_gated_focus_link();
int apply_scaled_effect_one();
int apply_scaled_effect_two();
int blink_map_position(unsigned char character, register int row, register int column);
int count_adjacent_kind_two QMAJIK_CALL_PARAMS((int row, int column));
int create_directional_fear_action QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_effect_record far *source));
int create_map_field();
int create_poison_effects();
int create_sensitivity();
int cure_poison();
int drain_positioned_actor();
int effect_resistance_succeeds QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int finish_item_poisoning();
int handle_resistance_message QMAJIK_CALL_PARAMS((qmajik_actor far *actor, char far *effect_message));
int has_four_kind_transitions QMAJIK_CALL_PARAMS((int row, int column));
int insert_node_after();
int noticing_roll QMAJIK_CALL_PARAMS((int row, int column));
int object_confusion_effect_tick();
int phase_actor_away();
int poison_item();
int possibly_escape_charm();
int prepend_effect_node QMAJIK_CALL_PARAMS((qmajik_effect_owner far *owner, qmajik_link_node far *effect));
int process_flinch();
int reduce_fear();
int regenerate_focus_actor();
int relocate_actor();
int relocate_feature_distant();
int remove_spirit();
int report_lingering_status();
int report_visible_effect();
int resist_fear QMAJIK_CALL_PARAMS((qmajik_actor far *actor, int modifier));
int restore_actor_resources();
int subtract_cell_light();
int update_actor_fleeing();
int update_paralyzed_actor();

#endif
