#include "qapi.h"
#include "statusui.h"
/* Creature status panels, descriptions, and related commands (C38740). */

#ifndef __clang__
extern int draw_hit_points(qmajik_actor far *context);
#endif
#ifndef __clang__
extern int draw_experience(qmajik_actor far *context);
#endif
#ifndef __clang__
extern int draw_level(qmajik_actor far *context);
#endif
#ifndef __clang__
extern int draw_armor_class(qmajik_actor far *context);
#endif
#ifndef __clang__
extern int draw_mana(qmajik_actor far *context);
#endif

/* Refresh the five creature panel lines in their fixed order - hits,
   experience ("EPS"), level, armour, mana (catalog 12 CREATURE_LINES). */
int refresh_creature_panel(void far *context)
{
    draw_hit_points(context);
    draw_experience(context);
    draw_level(context);
    draw_armor_class(context);
    draw_mana(context);
    return 0;
}

/*
 * This translation unit's original initialized-data order is independent of
 * its function order.  Keeping the declarations together also makes the
 * intentional workspace reuse visible instead of manufacturing duplicate
 * per-helper state.
 */
#define QMAJIK_STATUS_VIEW_DATA_OWNER 1

/*
 * The original segment begins with one zero word that no recovered code
 * references; MAJIK.EXE keeps it at offset 0 ahead of the name table.
 */
static int status_unreferenced_zero = 0;

extern char status_name_strength[];
extern char status_name_dexterity[];
extern char status_name_constitution[];
extern char status_name_intelligence[];
extern char status_name_wisdom[];
extern char status_name_charisma[];
extern char status_name_to_hit[];
extern char status_name_to_damage[];
extern char status_name_hit_points[];
extern char status_name_mana[];
extern char status_name_speed[];
extern char status_name_seeing[];

/* Row labels of the monster status screen: the six stats, then the
   to-hit/damage seeds, the hit-point, mana and pace pairs, and the
   stats+0x1a byte the game calls "seeing". */
char far *status_stat_names[STATUS_STAT_ROW_COUNT] = {
    status_name_strength,
    status_name_dexterity,
    status_name_constitution,
    status_name_intelligence,
    status_name_wisdom,
    status_name_charisma,
    status_name_to_hit,
    status_name_to_damage,
    status_name_hit_points,
    status_name_mana,
    status_name_speed,
    status_name_seeing
};

/* Effect kinds totalled over the first eight rows: strength 0x406,
   dexterity 0x41e, constitution 0x461, intelligence 0x41b, wisdom
   0x460, charisma 0x462, to hit 0x408, to damage 0x409. */
unsigned int status_attribute_keys[STATUS_ATTRIBUTE_ROW_COUNT] = {
    QMAJIK_TAG_STRENGTH, QMAJIK_TAG_DEXTERITY, QMAJIK_TAG_CONSTITUTION, QMAJIK_TAG_INTELLIGENCE, QMAJIK_TAG_WISDOM, QMAJIK_TAG_CHARISMA, QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_TAG_DAMAGE_BONUS
};

/* Condition effect kinds listed on the CONDITION line (zero = unused
   slot); each pairs with the descriptor index below. */
unsigned int status_effect_keys[STATUS_EFFECT_CONDITION_COUNT] = {
    0, 48, 56, 74, 75, 76, 0, 0,
    137, 127, 128, 0, 134, 0, 135, 143,
    0, 0, 151, QMAJIK_MASTER_VARIANT_MARK | 20, 9, 29, 42, 50,
    65, 80, 94, 126, 93, 168
};

enum status_flag_descriptor_index {
    STATUS_SEES_THROUGH_WALLS_DESCRIPTOR = 130,
    STATUS_CONFUSED_DESCRIPTOR = 156,
    STATUS_HIDDEN_DESCRIPTOR = 65,
    STATUS_SEES_HIDDEN_DESCRIPTOR = 66,
    STATUS_FLYING_DESCRIPTOR = 85,
    STATUS_LEVITATED_DESCRIPTOR = 87,
    STATUS_CANNOT_SEE_DESCRIPTOR = 138
};

/* A creature-flag test for the CONDITION line: the first four masks
   check the state byte at +0x2d, the last three the modes byte at
   +0x30; the descriptor word (low 15 bits) indexes the master variant
   table for the condition's name. */
qmajik_status_flag_condition status_flag_conditions[STATUS_FLAG_CONDITION_COUNT] = {
    {QMAJIK_CREATURE_SEES_THROUGH_WALLS,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_SEES_THROUGH_WALLS_DESCRIPTOR},
    {QMAJIK_CREATURE_CONFUSED,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_CONFUSED_DESCRIPTOR},
    {QMAJIK_CREATURE_HIDDEN,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_HIDDEN_DESCRIPTOR},
    {QMAJIK_CREATURE_SEES_HIDDEN,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_SEES_HIDDEN_DESCRIPTOR},
    {QMAJIK_CREATURE_FLYING,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_FLYING_DESCRIPTOR},
    {QMAJIK_CREATURE_LEVITATED,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_LEVITATED_DESCRIPTOR},
    {QMAJIK_CREATURE_CANNOT_SEE,
     QMAJIK_MASTER_VARIANT_MARK | STATUS_CANNOT_SEE_DESCRIPTOR}
};

/* Master-variant-table indices naming each condition effect above. */
unsigned int status_effect_descriptors[STATUS_EFFECT_CONDITION_COUNT] = {
    138, 11, 71, 31, 70, 29, 65, 66, 139, 6,
    7, 130, 131, 85, 132, 24, 87, 156, 113, 20,
    99, 23, 102, 30, 100, 101, 127, 128, 162, 170
};

/* The sixteen kind-zero creature variants available to the hero. */
int newgame_actor_variants[QMAJIK_HERO_VARIANT_COUNT] = {
    1, 11, 12, 2, 21, 3, 15, 4,
    13, 5, 20, 14, 6, 7, 8, 9
};

/* Class-1 item kinds rolled for the last five starting-pack items. */
int newgame_item_kinds[QMAJIK_NEWGAME_ITEM_KIND_COUNT] = {
    7, 8, 9, 10, 14, 16, 22, 24, 29, 30
};

char rumor_buffer[90] = {0};

/* Panel captions and formats (the FORMATS_BLOCK copies at 0x5_26A0,
   catalog 12); "EPS" prints the experience dword. */
static char royal_city_text[] = "Royal City";
static char city_sewers_text[] = "City Sewers";
static char dungeon_level_format[] = "DunLev %d";

static char hit_points_format[] = "HPS:%d";
static char energy_points_format[] = "EPS:%lu";
static char level_format[] = "LEV:%d";
static char armor_format[] = "AC:%d";
static char mana_format[] = "MANA:%d";
static char time_format[] = "TIME:%u";
static char no_rumors_text[] = "no rumors today";
static char rumors_file_name[] = "rumors.h";
static char read_mode[] = "r";
static char unintelligible_text[] = "it is unintelligable";
static char decoded_rumor_text[] = "you decode it, it says:";

char status_name_strength[] = "strength";
char status_name_dexterity[] = "dexterity";
char status_name_constitution[] = "constitution";
char status_name_intelligence[] = "intelligence";
char status_name_wisdom[] = "wisdom";
char status_name_charisma[] = "charisma";
char status_name_to_hit[] = "to hit";
char status_name_to_damage[] = "to damage";
char status_name_hit_points[] = "hit points";
char status_name_mana[] = "mana";
char status_name_speed[] = "speed";
char status_name_seeing[] = "seeing";

char status_title[] = "MONSTER STATUS";
char status_current_maximum[] = "CUR/MAX";
char status_continue[] = "  any key to continue";
char status_row_format[] = "%s:%s %d/%d";
char status_species_format[] = "SPECIE:    %s";
char status_disguise_species[] = "Human";
char status_type_format[] = "TYPE:      %s";
char status_disguise_type[] = "townsperson";
char status_level_format[] = "LEVEL:     %d";
char status_alignment_format[] = "ALIGNMENT: %s";
char status_condition_label[] = "CONDITION: ";
char status_wrapped_format[] = "%s,";
char status_hungry[] = "hungry";

static char status_action_no_monster[] = "can't see a monster there!";
static char status_action_no_knowledge[] =
    "you don't have the Knowledge yet!";

char newgame_first_line[] = "QUICK MAJIK";
char newgame_second_line[] = "(s)tart the game";
char newgame_third_line[] = "<ESC> out of game";
char newgame_prompt[] = "Choose one > ";

char panel_line_one[] = "QUICK MAJIK IS OVER";
char panel_line_two[] = "thanks for playing QUICK MAJIK";
char panel_line_three[] = "by NEUROSPORT";
char panel_line_four[] = "see readme.doc for details on how to";
char panel_line_five[] = "order the advanced player version";
char panel_line_six[] = "any key to exit";

static char get_no_hands[] = "monster has no hands or is crippled";
static char get_nothing_in_pack[] = "nothing in pack";
static char get_while_flying[] =
    "too hard to rummage in pack while flying ";
static char get_prompt[] = "Get what from pack?";
static char get_amount_prompt[] = "How many? [0 - %d] ";
static char get_nothing_taken[] = "nothing taken";
static char get_error_one[] = "gt1";
static char get_error_two[] = "gt2";
static char get_article[] = "the";
static char get_two_hands[] = " requires two hands.";
static char get_remove_prefix[] = "You will have to remove the";
static char get_remove_suffix[] = " first";
static char get_error_three[] = "gt3";
static char get_which_hand[] = "Put in which hand? ";
static char get_aborted[] = "aborted";
static char get_taken_suffix[] = " is taken from the pack.";
static char get_nothing_removed[] = "nothing removed";

#define shared_panel_record dungeon_level_panel_state
#define display_constants_record dungeon_level_display_constants
#define shared_panel dungeon_level_panel
#define display_constants dungeon_level_display
#include "dlevel.c"
#undef display_constants
#undef shared_panel
#undef display_constants_record
#undef shared_panel_record

#include "statusui.c"

#define status_record full_status_record
#include "status.c"
#undef status_record

#define QMAJIK_STATUS_VIEW_TRANSLATION_UNIT
#include "monstat.c"
#undef QMAJIK_STATUS_VIEW_TRANSLATION_UNIT
#include "newgame.c"
#include "sixpanel.c"
#include "getpack.c"
