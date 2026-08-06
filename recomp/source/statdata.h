#ifndef QMAJIK_STATUS_DATA_H
#define QMAJIK_STATUS_DATA_H

/* One semantic layout owns every actor-status message in the original
   initialized-data contribution. */
struct stat_data_layout {
    char pain_message[29];
    char player_better_message[16];
    char monster_better_message[16];
    char blessing_player_message[16];
    char shared_actor_prefix[5];
    char blessing_actor_suffix[12];
    char intoxication_first_message[19];
    char intoxication_seen_suffix[15];
    char intoxication_second_message[15];
    char intoxication_third_message[15];
    char intoxication_fourth_message[19];
    char restore_first_message[15];
    char restore_second_message[17];
    char restore_third_message[16];
    char curseapp_player_message[15];
    char curseapp_suffix[11];
    char paralyzation_player_message[24];
    char paralyzation_actor_message[22];
    char paralyzation_resist_player[25];
    char paralyzation_resist_actor[25];
    char resistance_ignore_self[14];
    char resistance_ignore_actor[28];
    char resistance_shudder_actor[27];
    char resistance_spell_self[21];
    char resistance_spell_actor[19];
    char lingering_status_format[17];
    char spell_command_die[26];
    char spell_command_give_up[30];
    char spell_command_halt[27];
    char spell_interrupted_message[29];
    char spell_player_format[12];
    char spell_actor_format[16];
    char regained_control_message[37];
    char actor_regained_control_suffix[37];
    char still_running_message[27];
    char scare_action_self[21];
    char scare_action_suffix[11];
    char no_effect_message[17];
    char fleeing_message[19];
    char charmed_text[22];
    char confusion_message[10];
    char spirit_removed_message[31];
    char spirit_missing_message[19];
    char regeneration_actor_format[8];
    char regeneration_actor_suffix[13];
    char regeneration_player_message[15];
    char flinch_message_self[18];
    char flinch_message_suffix[13];
    char flinch_message_blocked[35];
    char fire_extinguished_message[25];
    char rank_link_format[21];
    char sensitive_format[24];
    char light_message_format[21];
    char visible_effect_prefix_one[19];
    char visible_effect_prefix_two[22];
    char visible_effect_suffix[11];
    char silenced_message[18];
    char muffled_spell_message[26];
    char feel_protected_message[19];   /* actutil.c knows it by its old public name feel_protected_message */
    char protection_player_message[18];
    char protection_suffix[14];
    char first_linked_effect_message[20];
    char second_linked_effect_message[19];
    char linked_effects_complete_message[17];
    char object_missing_message[4];
    char object_self_message[26];
    char object_other_message[25];
    char poison_effect_message[15];
    char missing_object_message[4];
    char you_are_poisoned_message[17];
    char you_resist_poison_message[22];
    char it_resists_poison_message[22];
    char you_are_cured_message[15];
    char it_is_cured_message[12];
    char poison_reduced_message[22];
    char still_poisoned_message[24];
    char you_die_message[22];
    char it_dies_message[22];
    char poisoned_item_message[43];
    char no_fear_message[19];
    char less_fear_message[20];
    char player_subject[8];
    char other_subject[6];
    char resisted_running_message[35];
    char more_afraid_message[13];
    char courageous_message[20];
};

extern struct stat_data_layout stat_data;
extern char far shared_message_buffer[];

/* Contextual fragment names are typed views of the single owner above. */
#define pain_message stat_data.pain_message
#define player_better_message stat_data.player_better_message
#define monster_better_message stat_data.monster_better_message
#define blessing_player_message stat_data.blessing_player_message
#define blessing_message_buffer shared_message_buffer
#define blessing_actor_prefix stat_data.shared_actor_prefix
#define blessing_actor_suffix stat_data.blessing_actor_suffix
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
#define feel_protected_message stat_data.feel_protected_message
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

#endif
