/* Original initialized and shared status data, in Turbo C link order. */

struct stat_data_layout {
    char pain_message[29];
    char player_better_message[16];
    char monster_better_message[16];
    char effect408_player_message[16];
    char shared_actor_prefix[5];
    char effect408_actor_suffix[12];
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
    char feel_protected_message[19];   /* moreact.c knows it by its old public name feel_protected_message */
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

/* Unreferenced "ing!" tail the original data segment carries just ahead
   of the message buffer; kept to preserve the data layout. */
static char preceding_text_tail[6] = "ing!";
char shared_message_buffer[80] = {0};

static struct stat_data_layout stat_data = {
    "the monster cringes in pain!",
    "you feel better",
    "it feels better",
    "you are blessed",
    "the ",
    " is blessed",
    "you are stiffening",
    " is stiffening",
    "you are slower",
    "you are weaker",
    "you are less agile",
    "you are faster",
    "you are stronger",
    "you are nimbler",
    "you are cursed",
    " is cursed",
    "you are still paralyzed",
    "it is still paralyzed",
    "you resist paralyzation!",
    "it resists paralyzation!",
    "you ignore it",
    " ignores the annoying sound",
    " shudders and continues on",
    "you resist the spell",
    " resists the spell",
    "you are still %s",
    "a command is spoken: DIE!",
    "a command is spoken: GIVE UP!",
    "a command is spoken: HALT!",
    "the spellcast is interrupted",
    "you feel %s",
    "the %s feels %s",
    "you are more in control of your feet",
    " has regained control over it's feet",
    "you are still running away",
    "you are running away",
    " runs away",
    "it has no effect",
    "it turns and runs!",
    "you are still charmed",
    "WHA' HUH?",
    "you see a dark cloud dissipate",
    "no spirit is found",
    "the %s ",
    "regenerates!",
    "you regenerate",
    "you are splashed!",
    " is splashed",
    "fortunately you can breathe water!",
    "the fire is extinguished",
    "You detect the %s %s",
    "you are sensitive to %s",
    "you see the light %s",
    "the light from the",
    "the darkness from the",
    " goes out!",
    "you are silenced!",
    "the spellcast is muffled!",
    "you feel protected",
    "you are protected",
    " is protected",
    "it is less poisoned",
    "it is less spoiled",
    "item is now pure",
    "sd1",
    "you ate the spoiled food!",
    "it ate the spoiled food!",
    "it is poisoned",
    "ap1",
    "you are poisoned",
    "you resist the poison",
    "it resists the poison",
    "you are cured!",
    "it is cured",
    "the poison is reduced",
    "you are still poisoned!",
    "you die due to poison",
    "it dies due to poison",
    "item is now poisoned, spoiled, and unholy ",
    "you are not afraid",
    "you are less afraid",
    "you are",
    "it is",
    " really scared, but resist running",
    " more afraid",
    "you feel courageous"
};
