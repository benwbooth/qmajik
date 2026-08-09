#ifndef QMAJIK_STATUS_DATA_H
#define QMAJIK_STATUS_DATA_H

/* Actor-status text is stored as ordinary named C strings in its original
   declaration order.  The owning translation unit defines these arrays;
   callers use the names directly instead of preprocessor aliases into an
   anonymous aggregate. */
extern char status_pain_message[];
extern char player_better_message[];
extern char monster_better_message[];
extern char blessing_player_message[];
extern char shared_actor_prefix[];
extern char blessing_actor_suffix[];
extern char intoxication_first_message[];
extern char intoxication_seen_suffix[];
extern char intoxication_second_message[];
extern char intoxication_third_message[];
extern char intoxication_fourth_message[];
extern char restore_first_message[];
extern char restore_second_message[];
extern char restore_third_message[];
extern char curseapp_player_message[];
extern char curseapp_suffix[];
extern char paralyzation_player_message[];
extern char paralyzation_actor_message[];
extern char paralyzation_resist_player[];
extern char paralyzation_resist_actor[];
extern char resistance_ignore_self[];
extern char resistance_ignore_actor[];
extern char resistance_shudder_actor[];
extern char resistance_spell_self[];
extern char resistance_spell_actor[];
extern char lingering_status_format[];
extern char spell_command_die[];
extern char spell_command_give_up[];
extern char spell_command_halt[];
extern char spell_interrupted_message[];
extern char spell_player_format[];
extern char spell_actor_format[];
extern char regained_control_message[];
extern char actor_regained_control_suffix[];
extern char still_running_message[];
extern char scare_action_self[];
extern char scare_action_suffix[];
extern char no_effect_message[];
extern char fleeing_message[];
extern char charmed_text[];
extern char confusion_message[];
extern char spirit_removed_message[];
extern char spirit_missing_message[];
extern char regeneration_actor_format[];
extern char regeneration_actor_suffix[];
extern char regeneration_player_message[];
extern char flinch_message_self[];
extern char flinch_message_suffix[];
extern char flinch_message_blocked[];
extern char fire_extinguished_message[];
extern char rank_link_format[];
extern char sensitive_format[];
extern char light_message_format[];
extern char visible_effect_prefix_one[];
extern char visible_effect_prefix_two[];
extern char visible_effect_suffix[];
extern char silenced_message[];
extern char muffled_spell_message[];
extern char feel_protected_message[];
extern char protection_player_message[];
extern char protection_suffix[];
extern char first_linked_effect_message[];
extern char second_linked_effect_message[];
extern char linked_effects_complete_message[];
extern char object_missing_message[];
extern char object_self_message[];
extern char object_other_message[];
extern char poison_effect_message[];
extern char missing_object_message[];
extern char you_are_poisoned_message[];
extern char you_resist_poison_message[];
extern char it_resists_poison_message[];
extern char you_are_cured_message[];
extern char it_is_cured_message[];
extern char poison_reduced_message[];
extern char still_poisoned_message[];
extern char you_die_message[];
extern char it_dies_message[];
extern char poisoned_item_message[];
extern char no_fear_message[];
extern char less_fear_message[];
extern char player_subject[];
extern char other_subject[];
extern char resisted_running_message[];
extern char more_afraid_message[];
extern char courageous_message[];

extern char far shared_message_buffer[];

#endif
