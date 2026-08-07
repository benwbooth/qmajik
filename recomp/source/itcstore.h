/*
 * Private storage definitions for itemcmd.c: item-command state and item-command text.
 *
 * This file is included exactly once, at the original declaration
 * position in its owning translation unit.  Keeping the definitions
 * there preserves Turbo C data order and linker relocations.  Raw bytes
 * remain only where the executable image has not yet been decoded into
 * trustworthy field-level semantics.  Do not include this file elsewhere.
 */
/* ===== Begin inlined source: ITCMDATA.C ===== */
/* Item-command menu and message data recovered from MAJIK.EXE. */
/* This is serialized data, so byte-image literals stay hexadecimal;
   pointer slots remain real linker fixups and carry stable ordinals. */
#include "itcdata.h"
item_command_data_layout item_command_data = {
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
    (void far *)itcmd_text_strength,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_dexterity,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_intelligence,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_wisdom,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_constitution,
    {
        0x00, 0x00,
    },
    (void far *)itcmd_text_charisma,
    {
        0x00, 0x00,
    },
};

char itcmd_no_applicable_objects[] = "no applicable objects";
char itcmd_applicable_object_prompt[] = "Which one: ";
char itcmd_menu_line_format[] = "%s%s";
char itcmd_menu_prompt_separator[] = " [";
char itcmd_menu_range_separator[] = " - ";
char itcmd_menu_more_marker[] = ", <SPACE> next page, - previous page,";
char itcmd_menu_prompt_suffix[] = " <ESC> ] ";
char itcmd_target_prompt[] = "arrows to pick, Enter to select or <esc>";
char itcmd_target_cursor_text[] = "+";
char itcmd_player_less_hungry[] = "you are less hungry";
char itcmd_actor_less_hungry[] = "it is less hungry";
char itcmd_player_chokes[] = "you choke over your food";
char itcmd_actor_chokes[] = "it chokes over its food";
char itcmd_heimlich_message[] = "Who's Heimlich...?";
char itcmd_player_coughs[] = "you cough up the food";
char itcmd_actor_coughs[] = "it coughs up the food";
char itcmd_player_bloated[] = "you are bloated from self-indulgence";
char itcmd_actor_bloated[] = "it is bloated";
char itcmd_player_stuffed[] = "you are stuffed";
char itcmd_actor_stuffed[] = "it is stuffed";
char itcmd_food_effect_message[] = "the effects of food abuse wear off";
char itcmd_fungus_dead_player[] = "you starve to death";
char itcmd_fungus_dead_owner[] = "your tame monster starves to death";
char itcmd_fungus_low_player[] = "you are starving to death";
char itcmd_fungus_low_owner[] = "your tame monster is starving to death";
char itcmd_fungus_growing_player[] = "you are famished";
char itcmd_fungus_growing_owner[] = "your tame monster is famished";
char itcmd_fungus_spreading_player[] = "you are weak from hunger";
char itcmd_fungus_spreading_owner[] = "your tame monster is weak from hunger";
char itcmd_fungus_high_player[] = "you are very hungry";
char itcmd_fungus_high_owner[] = "your tame monster is very hungry";
char itcmd_fungus_final_player[] = "you are hungry";
char itcmd_fungus_final_owner[] = "your tame monster is hungry";
char itcmd_pool_out_of_memory[] = "out of memory";
char itcmd_action_wu_no_monster[] = "can't see a monster there!";
char itcmd_action_wu_weight[] = "he weighs %d lbs";
char itcmd_action_wu_capacity[] = "he can carry %d lbs";
char itcmd_text_strength[] = "strength";
char itcmd_text_dexterity[] = "dexterity";
char itcmd_text_intelligence[] = "intelligence";
char itcmd_text_wisdom[] = "wisdom";
char itcmd_text_constitution[] = "constitution";
char itcmd_text_charisma[] = "charisma";
char itcmd_quaff_confused[] = "too confused to quaff!";
char itcmd_quaff_fountain_prompt[] = "drink from fountain? (y/n)";
char itcmd_quaff_prefix[] = "You drink the";
char itcmd_quaff_twitch[] = "your hands twitch";
char itcmd_quaff_nothing[] = "Nothing quaffed";
char itcmd_quaff_no_hands[] = "You have no hands!";
char itcmd_invoke_confused[] = "too confused to invoke!";
char itcmd_innate_none_available[] = "nothing to invoke";
char itcmd_invoke_select_prompt[] = "Invoke what? ";
char itcmd_innate_none_selected[] = "Nothing invoked";
char itcmd_innate_not_enough_mana[] = "not enuff mana!";
char itcmd_innate_missing_handler[] = "inv1";
char itcmd_invoke_prompt[] = "Invoke (i)tem or (a)bility or <ESC>? ";
char itcmd_invoke_ability_suffix[] = "intrinsic ability";
char itcmd_invoke_nothing_available[] = "nothing to invoke!";
char itcmd_invoke_nothing_selected[] = "nothing invoked";
char itcmd_invoke_missing_handler[] = "inv9";
/* ===== End inlined source: ITCMDATA.C ===== */
