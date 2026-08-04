/* Original actor-status and map-effect translation unit. */

#define QMAJIK_NATIVE_DATA_STAT 1
#include "statdata.c"

/* The original object shared one DATA contribution across these routines. */
#define pain_message stat_data.pain_message
#define player_better_message stat_data.player_better_message
#define monster_better_message stat_data.monster_better_message
#define effect408_player_message stat_data.effect408_player_message
#define effect408_message_buffer shared_message_buffer
#define effect408_actor_prefix stat_data.shared_actor_prefix
#define effect408_actor_suffix stat_data.effect408_actor_suffix
#define intoxication_message_buffer shared_message_buffer
#define intoxication_prefix stat_data.shared_actor_prefix
#define intoxication_first_message stat_data.intoxication_first_message
#define intoxication_seen_suffix stat_data.intoxication_seen_suffix
#define intoxication_second_message stat_data.intoxication_second_message
#define intoxication_third_message stat_data.intoxication_third_message
#define intoxication_fourth_message stat_data.intoxication_fourth_message
#define restore_first_message stat_data.restore_first_message
#define restore_second_message stat_data.restore_second_message
#define restore_third_message stat_data.restore_third_message
#define curseapp_player_message stat_data.curseapp_player_message
#define curseapp_suffix stat_data.curseapp_suffix
#define curseapp_message_buffer shared_message_buffer
#define curseapp_prefix stat_data.shared_actor_prefix
#define paralyzation_player_message stat_data.paralyzation_player_message
#define paralyzation_actor_message stat_data.paralyzation_actor_message
#define paralyzation_resist_player stat_data.paralyzation_resist_player
#define paralyzation_resist_actor stat_data.paralyzation_resist_actor
#define resistance_message_buffer shared_message_buffer
#define resistance_prefix stat_data.shared_actor_prefix
#define resistance_ignore_self stat_data.resistance_ignore_self
#define resistance_ignore_actor stat_data.resistance_ignore_actor
#define resistance_shudder_actor stat_data.resistance_shudder_actor
#define resistance_spell_self stat_data.resistance_spell_self
#define resistance_spell_actor stat_data.resistance_spell_actor
#define lingering_status_message_buffer shared_message_buffer
#define lingering_status_format stat_data.lingering_status_format
#define spell_message_buffer shared_message_buffer
#define spell_command_die stat_data.spell_command_die
#define spell_command_give_up stat_data.spell_command_give_up
#define spell_command_halt stat_data.spell_command_halt
#define spell_interrupted_message stat_data.spell_interrupted_message
#define spell_player_format stat_data.spell_player_format
#define spell_actor_format stat_data.spell_actor_format
#define flee_message_buffer shared_message_buffer
#define regained_control_message stat_data.regained_control_message
#define actor_prefix stat_data.shared_actor_prefix
#define actor_regained_control_suffix stat_data.actor_regained_control_suffix
#define still_running_message stat_data.still_running_message
#define scare_action_message shared_message_buffer
#define scare_action_prefix stat_data.shared_actor_prefix
#define scare_action_self stat_data.scare_action_self
#define scare_action_suffix stat_data.scare_action_suffix
#define no_effect_message stat_data.no_effect_message
#define fleeing_message stat_data.fleeing_message
#define charmed_text stat_data.charmed_text
#define confusion_message stat_data.confusion_message
#define spirit_removed_message stat_data.spirit_removed_message
#define spirit_missing_message stat_data.spirit_missing_message
#define regeneration_message_buffer shared_message_buffer
#define regeneration_actor_format stat_data.regeneration_actor_format
#define regeneration_actor_suffix stat_data.regeneration_actor_suffix
#define regeneration_player_message stat_data.regeneration_player_message
#define flinch_message_buffer shared_message_buffer
#define flinch_message_prefix stat_data.shared_actor_prefix
#define flinch_message_self stat_data.flinch_message_self
#define flinch_message_suffix stat_data.flinch_message_suffix
#define flinch_message_blocked stat_data.flinch_message_blocked
#define fire_extinguished_message stat_data.fire_extinguished_message
#define rank_link_message shared_message_buffer
#define rank_link_format stat_data.rank_link_format
#define sensitivity_message_buffer shared_message_buffer
#define sensitive_format stat_data.sensitive_format
#define light_message_buffer shared_message_buffer
#define light_message_format stat_data.light_message_format
#define visible_effect_message shared_message_buffer
#define visible_effect_prefix_one stat_data.visible_effect_prefix_one
#define visible_effect_prefix_two stat_data.visible_effect_prefix_two
#define visible_effect_suffix stat_data.visible_effect_suffix
#define silenced_message stat_data.silenced_message
#define muffled_spell_message stat_data.muffled_spell_message
#define message_04d7 stat_data.feel_protected_message
#define protection_message_buffer shared_message_buffer
#define protection_prefix stat_data.shared_actor_prefix
#define protection_player_message stat_data.protection_player_message
#define protection_suffix stat_data.protection_suffix
#define first_linked_effect_message stat_data.first_linked_effect_message
#define second_linked_effect_message stat_data.second_linked_effect_message
#define linked_effects_complete_message stat_data.linked_effects_complete_message
#define object_missing_message stat_data.object_missing_message
#define object_self_message stat_data.object_self_message
#define object_other_message stat_data.object_other_message
#define poison_effect_message stat_data.poison_effect_message
#define missing_object_message stat_data.missing_object_message
#define you_are_poisoned_message stat_data.you_are_poisoned_message
#define you_resist_poison_message stat_data.you_resist_poison_message
#define it_resists_poison_message stat_data.it_resists_poison_message
#define you_are_cured_message stat_data.you_are_cured_message
#define it_is_cured_message stat_data.it_is_cured_message
#define poison_reduced_message stat_data.poison_reduced_message
#define still_poisoned_message stat_data.still_poisoned_message
#define you_die_message stat_data.you_die_message
#define it_dies_message stat_data.it_dies_message
#define poisoned_item_message stat_data.poisoned_item_message
#define no_fear_message stat_data.no_fear_message
#define less_fear_message stat_data.less_fear_message
#define player_subject stat_data.player_subject
#define other_subject stat_data.other_subject
#define resisted_running_message stat_data.resisted_running_message
#define more_afraid_message stat_data.more_afraid_message
#define courageous_message stat_data.courageous_message
#define fear_message_buffer shared_message_buffer

#define QMAJIK_STATUS_TRANSLATION_UNIT

#define actor_record resist_actor_record
#define effect_record resist_effect_record
#define status_record resist_status_record
#include "resist.c"
#undef status_record
#undef effect_record
#undef actor_record

#define allocated_words effect_allocated_words
#define guarded_record word_guarded_record
#define positioned_record word_positioned_record
#define target_detail word_target_detail
#define targeted_record word_targeted_record
#define value_record word_value_record
#define QMAJIK_SEGMENT 0x21b3
#define QMAJIK_PART 1
#include "wrappers.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#define value_record record_leaf_value_record
#define pointer_flags record_leaf_pointer_flags
#define map_cell record_leaf_map_cell
#define map_row record_leaf_map_row
#define flag_record record_leaf_flag_record
#define map_grid record_leaf_map_grid
#define QMAJIK_SEGMENT 0x21b3
#define QMAJIK_PART 1
#include "leaves.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef flag_record
#undef map_grid
#undef map_row
#undef map_cell
#undef pointer_flags
#undef value_record

#include "gapins.c"
#include "linkins.c"
#include "blink.c"

#define actor_record healing_actor_record
#define effect_record healing_effect_record
#define status_record healing_status_record
#define shared_actor_state_record healing_shared_actor_state_record
#include "healhurt.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef status_record
#undef effect_record
#undef actor_record

#define amount_record scaled_amount_record
#define shared_actor_state_record scaled_shared_actor_state_record
#include "scaled.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef amount_record

#define create_effect408_record create_word_record
#define link_effect408_records insert_node_after
#define mark_effect408_position blink_map_position
#include "efx408.c"
#undef mark_effect408_position
#undef link_effect408_records
#undef create_effect408_record
#include "intox.c"

#define actor_record restore_actor_record
#define shared_actor_state_record restore_shared_actor_state_record
#define source_effect restore_source_effect
#include "restore.c"
#undef source_effect
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define create_curseapp_record create_word_record
#define link_curseapp_records insert_node_after
#define mark_curseapp_position blink_map_position
#include "curseapp.c"
#undef mark_curseapp_position
#undef link_curseapp_records
#undef create_curseapp_record
#include "paralyze.c"
#define actor_resists_effect effect_resistance_succeeds
#include "resmsg.c"
#undef actor_resists_effect

#define message_buffer lingering_status_message_buffer
#define actor_record flinch_actor_record
#define effect_record flinch_effect_record
#define shared_actor_state_record flinch_shared_actor_state_record
#include "flinch.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record
#undef message_buffer

#define handle_spoken_command handle_resistance_message
#include "spellfx.c"
#undef handle_spoken_command

#define actor_record fleeing_actor_record
#define action_record fleeing_action_record
#define shared_actor_state_record fleeing_shared_actor_state_record
#include "flee.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef action_record
#undef actor_record

#define actor_record fear_action_actor_record
#define source_effect fear_action_source_effect
#define shared_actor_state_record fear_action_shared_actor_state_record
#include "scareact.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef source_effect
#undef actor_record

#define actor_record flee_gate_actor_record
#define start_actor_fleeing create_directional_fear_action
#include "fleechk.c"
#undef start_actor_fleeing
#undef actor_record

#include "charm.c"
#define actor_record confused_actor_record
#define action_record confused_action_record
#define QMAJIK_MOVE_TRANSLATION_UNIT
#include "wandconf.c"
#undef QMAJIK_MOVE_TRANSLATION_UNIT
#undef action_record
#undef actor_record

#define actor_record spirit_actor_record
#include "spirit.c"
#undef actor_record

#include "regen.c"

#define value_record decay_leaf_value_record
#define pointer_flags decay_leaf_pointer_flags
#define map_cell decay_leaf_map_cell
#define map_row decay_leaf_map_row
#define flag_record decay_leaf_flag_record
#define map_grid decay_leaf_map_grid
#define QMAJIK_SEGMENT 0x21b3
#define QMAJIK_PART 2
#include "leaves.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef flag_record
#undef map_grid
#undef map_row
#undef map_cell
#undef pointer_flags
#undef value_record

#define actor_record displaced_actor_record
#define shared_actor_state_record displaced_shared_actor_state_record
#include "flnchawy.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef actor_record

#define allocate_generated_field create_word_record
#define link_generated_fields insert_node_after
#include "fieldnew.c"
#undef link_generated_fields
#undef allocate_generated_field
#define QMAJIK_SEGMENT 0x21b3
#include "gridcalc.c"
#undef QMAJIK_SEGMENT

#define actor_record rank_actor_record
#define source_effect rank_source_effect
#define shared_actor_state_record rank_shared_actor_state_record
#define place_map_glyph blink_map_position
#include "ranklink.c"
#undef place_map_glyph
#undef shared_actor_state
#undef shared_actor_state_record
#undef source_effect
#undef actor_record

#define message_buffer sensitivity_message_buffer
#include "sensitiv.c"
#undef message_buffer
#define QMAJIK_SEGMENT 0x21b3
#include "farwrap.c"
#undef QMAJIK_SEGMENT
#define create_light_record create_word_record
#define link_light_records insert_node_after
#include "lightfx.c"
#undef link_light_records
#undef create_light_record

#define actor_record message_actor_record
#define effect_record message_effect_record
#define shared_actor_state_record message_shared_actor_state_record
#include "effmsg.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef effect_record
#undef actor_record

#define amount_record cell_amount_record
#define map_cell cell_amount_map_cell
#define map_row cell_amount_map_row
#define source_record cell_amount_source_record
#define shared_map_state_record cell_amount_shared_map_state_record
#include "cellamt.c"
#undef shared_map_state
#undef shared_map_state_record
#undef source_record
#undef map_row
#undef map_cell
#undef amount_record

#define actor_record silence_actor_record
#define effect_record silence_effect_record
#define map_cell silence_map_cell
#define map_row silence_map_row
#define source_record silence_source_record
#define shared_map_state_record silence_shared_map_state_record
#include "silence.c"
#undef shared_map_state
#undef shared_map_state_record
#undef source_record
#undef map_row
#undef map_cell
#undef effect_record
#undef actor_record

#define QMAJIK_SEGMENT 0x21b3
#include "moreact.c"
#undef QMAJIK_SEGMENT
#define create_protection_record create_word_record
#define link_protection_records insert_node_after
#define mark_protection_position blink_map_position
#include "protect.c"
#undef mark_protection_position
#undef link_protection_records
#undef create_protection_record

#define shared_actor_state_record linked_shared_actor_state_record
#define source_record linked_source_record
#include "linkfx.c"
#undef shared_actor_state
#undef source_record
#undef shared_actor_state_record

#define allocated_words word_allocated_words
#define guarded_record effect_guarded_record
#define positioned_record effect_positioned_record
#define target_detail effect_target_detail
#define targeted_record effect_targeted_record
#define value_record effect_value_record
#define QMAJIK_SEGMENT 0x21b3
#define QMAJIK_PART 2
#include "wrappers.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef value_record
#undef targeted_record
#undef target_detail
#undef positioned_record
#undef guarded_record
#undef allocated_words

#define actor_record drain_actor_record
#define map_cell drain_map_cell
#define map_row drain_map_row
#define shared_map_state_record drain_shared_map_state_record
#define source_effect drain_source_effect
#include "objdrain.c"
#undef shared_map_state
#undef source_effect
#undef shared_map_state_record
#undef map_row
#undef map_cell
#undef actor_record

#define actor_status poison_actor_status
#define compact_position poison_compact_position
#define effect_record poison_effect_record
#define map_cell poison_map_cell
#define map_row poison_map_row
#define source_record poison_source_record
#define create_effect_record create_word_record
#define link_effect_records insert_node_after
#define poisoned_message poison_effect_message
#include "poisonfx.c"
#undef poisoned_message
#undef link_effect_records
#undef create_effect_record
#undef shared_map_state
#undef source_record
#undef map_row
#undef map_cell
#undef effect_record
#undef compact_position
#undef actor_status

#define poisoned_message poisoned_item_message
#include "poison.c"
#undef poisoned_message
#define message_buffer fear_message_buffer
#define start_actor_fleeing create_directional_fear_action
#include "fear.c"
#undef start_actor_fleeing
#undef message_buffer
#undef shared_fear_state

/* ---- next historical module of the C21B30 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

#include "gstate.h"
/* Contiguous default-frame modules at the end of C21B3. */

extern unsigned char display_mode;
extern int play_sound_effect();
extern void detach_actor_from_cell();
extern void moveto();
extern int map_cell_glyph();
extern int position_is_in_view();
extern void putimage();
extern void draw_game_text();
extern int write_message_line();
extern int abs();
extern int position_in_bounds();
extern int cell_accepts_object();
extern void place_cell_payload();
extern int record_is_in_view();
extern int adjust_scrolling_view();
extern int refresh_actor_view_edges();

#include "relact.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "wa21b3.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "relfeat.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "phase.c"
