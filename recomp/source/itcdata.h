#ifndef QMAJIK_ITEM_COMMAND_DATA_H
#define QMAJIK_ITEM_COMMAND_DATA_H

/* Canonical layout and declaration for the item-command arena, menu-pointer
   slots, and message text.  Individual command fragments take typed views of
   this one object; they do not own substitute arrays or strings. */
typedef struct item_command_data_layout {
    unsigned char item_command_prefix[6];
    char far *attribute_strength_text;
    unsigned char attribute_strength_state[2];
    char far *attribute_dexterity_text;
    unsigned char attribute_dexterity_state[2];
    char far *attribute_intelligence_text;
    unsigned char attribute_intelligence_state[2];
    char far *attribute_wisdom_text;
    unsigned char attribute_wisdom_state[2];
    char far *attribute_constitution_text;
    unsigned char attribute_constitution_state[2];
    char far *attribute_charisma_text;
    unsigned char item_command_text_prefix[2];
} item_command_data_layout;

extern item_command_data_layout item_command_data;

extern char itcmd_no_applicable_objects[];
extern char itcmd_applicable_object_prompt[];
extern char itcmd_menu_line_format[];
extern char itcmd_menu_prompt_separator[];
extern char itcmd_menu_range_separator[];
extern char itcmd_menu_more_marker[];
extern char itcmd_menu_prompt_suffix[];
extern char itcmd_target_prompt[];
extern char itcmd_target_cursor_text[];
extern char itcmd_player_less_hungry[];
extern char itcmd_actor_less_hungry[];
extern char itcmd_player_chokes[];
extern char itcmd_actor_chokes[];
extern char itcmd_heimlich_message[];
extern char itcmd_player_coughs[];
extern char itcmd_actor_coughs[];
extern char itcmd_player_bloated[];
extern char itcmd_actor_bloated[];
extern char itcmd_player_stuffed[];
extern char itcmd_actor_stuffed[];
extern char itcmd_food_effect_message[];
extern char itcmd_fungus_dead_player[];
extern char itcmd_fungus_dead_owner[];
extern char itcmd_fungus_low_player[];
extern char itcmd_fungus_low_owner[];
extern char itcmd_fungus_growing_player[];
extern char itcmd_fungus_growing_owner[];
extern char itcmd_fungus_spreading_player[];
extern char itcmd_fungus_spreading_owner[];
extern char itcmd_fungus_high_player[];
extern char itcmd_fungus_high_owner[];
extern char itcmd_fungus_final_player[];
extern char itcmd_fungus_final_owner[];
extern char itcmd_pool_out_of_memory[];
extern char itcmd_action_wu_no_monster[];
extern char itcmd_action_wu_weight[];
extern char itcmd_action_wu_capacity[];
extern char itcmd_text_strength[];
extern char itcmd_text_dexterity[];
extern char itcmd_text_intelligence[];
extern char itcmd_text_wisdom[];
extern char itcmd_text_constitution[];
extern char itcmd_text_charisma[];
extern char itcmd_quaff_confused[];
extern char itcmd_quaff_fountain_prompt[];
extern char itcmd_quaff_prefix[];
extern char itcmd_quaff_twitch[];
extern char itcmd_quaff_nothing[];
extern char itcmd_quaff_no_hands[];
extern char itcmd_invoke_confused[];
extern char itcmd_innate_none_available[];
extern char itcmd_invoke_select_prompt[];
extern char itcmd_innate_none_selected[];
extern char itcmd_innate_not_enough_mana[];
extern char itcmd_innate_missing_handler[];
extern char itcmd_invoke_prompt[];
extern char itcmd_invoke_ability_suffix[];
extern char itcmd_invoke_nothing_available[];
extern char itcmd_invoke_nothing_selected[];
extern char itcmd_invoke_missing_handler[];

#define QMAJIK_ITEM_COMMAND_POINTER(type, offset) \
    (*(type far * near *)((unsigned char near *)&item_command_data + (offset)))
#define QMAJIK_ITEM_COMMAND_WORD(offset) \
    (*(unsigned near *)((unsigned char near *)&item_command_data + (offset)))

#endif
