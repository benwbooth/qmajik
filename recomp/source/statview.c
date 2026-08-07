#define QMAJIK_TURBO_CALL_HEADER "stvcall.h"
#include "qapi.h"
#include "statusui.h"
#include "viewdata.h"
/* Creature status panels, descriptions, and related commands (C38740). */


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
char royal_city_text[] = "Royal City";
char city_sewers_text[] = "City Sewers";
char dungeon_level_format[] = "DunLev %d";

char hit_points_format[] = "HPS:%d";
char energy_points_format[] = "EPS:%lu";
char level_format[] = "LEV:%d";
char armor_format[] = "AC:%d";
char mana_format[] = "MANA:%d";
char time_format[] = "TIME:%u";
char no_rumors_text[] = "no rumors today";
char rumors_file_name[] = "rumors.h";
char read_mode[] = "r";
char unintelligible_text[] = "it is unintelligable";
char decoded_rumor_text[] = "you decode it, it says:";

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

char status_action_no_monster[] = "can't see a monster there!";
char status_action_no_knowledge[] =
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

char get_no_hands[] = "monster has no hands or is crippled";
char get_nothing_in_pack[] = "nothing in pack";
char get_while_flying[] =
    "too hard to rummage in pack while flying ";
char get_prompt[] = "Get what from pack?";
char get_amount_prompt[] = "How many? [0 - %d] ";
char get_nothing_taken[] = "nothing taken";
char get_error_one[] = "gt1";
char get_error_two[] = "gt2";
char get_article[] = "the";
char get_two_hands[] = " requires two hands.";
char get_remove_prefix[] = "You will have to remove the";
char get_remove_suffix[] = " first";
char get_error_three[] = "gt3";
char get_which_hand[] = "Put in which hand? ";
char get_aborted[] = "aborted";
char get_taken_suffix[] = " is taken from the pack.";
char get_nothing_removed[] = "nothing removed";

#define shared_panel_record dungeon_level_panel_state
#define display_constants_record dungeon_level_display_constants
#define shared_panel dungeon_level_panel
#define display_constants dungeon_level_display
/* ===== Begin inlined source: dlevel.c ===== */
#include "qapi.h"
#include "viewdata.h"
#include "gstate.h"
#include "display.h"
/* Dungeon-level heading renderer recovered from MAJIK.EXE. */

enum dungeon_heading_layout {
    DUNGEON_HEADING_IMAGE_RUN_LENGTH = 1,
    DUNGEON_HEADING_FIRST_LEVEL = 1,
    DUNGEON_HEADING_SEWER_LEVEL = 2,
    DUNGEON_HEADING_HEIGHT_DIVISOR = 2,
    DUNGEON_HEADING_BASELINE_OFFSET = 5
};

extern unsigned char video_class;
extern char far shared_message_buffer[];
#define shared_panel shared_game_state
#define display_constants                                      \
    (*(qmajik_display_runtime far *)                            \
          ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))


/* Draw the panel's first line: "Royal City" on level 1, "City Sewers"
   on level 2, "DunLev %d" below; the panel column sits one gap past
   the view height, scaled by the square step across. */
int draw_dungeon_level_heading(void)
{
    draw_image_run(shared_panel.view_rows +
                         display_constants.panel_gap,
                     DUNGEON_HEADING_IMAGE_RUN_LENGTH);
    moveto((shared_panel.view_rows +
                          display_constants.panel_gap) *
                             display_constants.cell_width,
                         display_constants.character_height /
                             DUNGEON_HEADING_HEIGHT_DIVISOR +
                         DUNGEON_HEADING_BASELINE_OFFSET);
    if (shared_panel.dungeon_level == DUNGEON_HEADING_FIRST_LEVEL) {
        draw_game_text(display_constants.text_colour, royal_city_text);
    } else if (shared_panel.dungeon_level ==
               DUNGEON_HEADING_SEWER_LEVEL) {
        draw_game_text(display_constants.text_colour, city_sewers_text);
    } else {
        sprintf(shared_message_buffer, dungeon_level_format,
                shared_panel.dungeon_level);
        draw_game_text(display_constants.text_colour, shared_message_buffer);
    }
    return 0;
}
/* ===== End inlined source: dlevel.c ===== */
#undef display_constants
#undef shared_panel
#undef display_constants_record
#undef shared_panel_record

/* ===== Begin inlined source: statusui.c ===== */
#include "qapi.h"
#include "mapaddr.h"
#include "viewdata.h"
#include "gstate.h"
/* Status-panel and text-input helpers recovered from MAJIK.EXE. */

enum status_panel_line {
    STATUS_PANEL_HIT_POINTS_LINE = 2,
    STATUS_PANEL_EXPERIENCE_LINE = 3,
    STATUS_PANEL_LEVEL_LINE = 4,
    STATUS_PANEL_ARMOR_LINE = 5,
    STATUS_PANEL_MANA_LINE = 6,
    STATUS_PANEL_TIME_LINE = 7
};

enum status_ui_layout {
    STATUS_DISPLAY_PREFIX_BYTES = 14,
    STATUS_DISPLAY_SETUP_MIDDLE_BYTES = 2427,
    STATUS_DISPLAY_MESSAGE_X_BYTES = 8,
    STATUS_DISPLAY_COLOUR_BYTES = 6,
    STATUS_DISPLAY_MORE_COLOUR_BYTES = 10,
    STATUS_INPUT_STATE_PREFIX_BYTES = 20,
    STATUS_RUMOR_BUFFER_BYTES = 123,
    STATUS_RUMOR_COUNT_TEXT_BYTES = 8
};

enum status_ui_rule {
    STATUS_TEXT_VERTICAL_DIVISOR = 2,
    STATUS_TEXT_BASELINE_OFFSET = 5,
    STATUS_KEY_BACKSPACE = 8,
    STATUS_KEY_RETURN = 13,
    STATUS_KEY_ESCAPE = 27,
    STATUS_DECIMAL_RADIX = 10,
    STATUS_HEXADECIMAL_RADIX = 16,
    STATUS_HEX_PREFIX_BYTES = 2,
    STATUS_HEX_ALPHA_OFFSET = 'A' - 10,
    STATUS_RUMOR_INTELLIGENCE_MINIMUM = 14,
    STATUS_RUMOR_FAILURE_ROLL = 20,
    STATUS_RUMOR_FAILURE_LIMIT = 10,
    STATUS_RUMOR_ROTATION = 13,
    STATUS_RUMOR_CHARACTER_BAND = 58
};

/* Turbo C's own FILE layout, spelled out for the buffered reads below. */
typedef struct file_record {
    short level;
    unsigned flags;
    char descriptor;
    unsigned char hold;
    short buffer_size;
    unsigned char far *buffer;
    unsigned char far *current;
    unsigned is_temporary;
    short token;
} FILE;

#include "fileapi.h"

/* Display setup block view (video_class - 0x971 = 0x5_1940, catalog 12). */
struct display_constants_record {
    char before_panel_gap[STATUS_DISPLAY_PREFIX_BYTES];
    int panel_gap;              /* +0x0e (0x5_194E) */
    char setup_middle[STATUS_DISPLAY_SETUP_MIDDLE_BYTES];
    unsigned int step_across;   /* +0x98b (0x5_22CB): square's pixel step across */
    char message_x_words[STATUS_DISPLAY_MESSAGE_X_BYTES];
    int char_width;             /* +0x995 (0x5_22D5): measured from "A" */
    char colour_words[STATUS_DISPLAY_COLOUR_BYTES];
    int text_color;             /* +0x99d (0x5_22DD) */
    char more_colour_words[STATUS_DISPLAY_MORE_COLOUR_BYTES];
    int char_height;            /* +0x9a9 (0x5_22E9) */
};

/* Text-input bookkeeping in the map_runtime_data block; only the running length
   at +0x14 is touched. */
struct text_input_state_record {
    char input_state_prefix[STATUS_INPUT_STATE_PREFIX_BYTES];
    int length;
};

extern unsigned char video_class;
extern char far shared_message_buffer[];
#define display_constants                                      \
    (*(struct display_constants_record far *)                  \
          ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define text_input_state \
    (*(struct text_input_state_record far *)&map_runtime_data)


/* Panel line 2: current hit points ("HPS:%d"). */
int draw_hit_points(qmajik_actor far *actor)
{
    draw_image_run(shared_game_state.view_rows +
                         display_constants.panel_gap,
                     STATUS_PANEL_HIT_POINTS_LINE);
    moveto((shared_game_state.view_rows +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height /
                              STATUS_TEXT_VERTICAL_DIVISOR +
                          STATUS_TEXT_BASELINE_OFFSET) *
                             STATUS_PANEL_HIT_POINTS_LINE);
    sprintf(shared_message_buffer, hit_points_format,
            actor->stats->hit_points);
    draw_game_text(display_constants.text_color, shared_message_buffer);
    return 0;
}

/* Panel line 3: experience points ("EPS:%lu" - the stats dword at +0x14). */
int draw_experience(qmajik_actor far *actor)
{
    draw_image_run(shared_game_state.view_rows +
                         display_constants.panel_gap,
                     STATUS_PANEL_EXPERIENCE_LINE);
    moveto((shared_game_state.view_rows +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height /
                              STATUS_TEXT_VERTICAL_DIVISOR +
                          STATUS_TEXT_BASELINE_OFFSET) *
                             STATUS_PANEL_EXPERIENCE_LINE);
    sprintf(shared_message_buffer, energy_points_format,
            actor->stats->experience);
    draw_game_text(display_constants.text_color, shared_message_buffer);
    return 0;
}

/* Panel line 4: the creature's level ("LEV:%d"). */
int draw_level(qmajik_actor far *actor)
{
    draw_image_run(shared_game_state.view_rows +
                         display_constants.panel_gap,
                     STATUS_PANEL_LEVEL_LINE);
    moveto((shared_game_state.view_rows +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height /
                              STATUS_TEXT_VERTICAL_DIVISOR +
                          STATUS_TEXT_BASELINE_OFFSET) *
                             STATUS_PANEL_LEVEL_LINE);
    sprintf(shared_message_buffer, level_format, actor->level);
    draw_game_text(display_constants.text_color, shared_message_buffer);
    return 0;
}

/* Panel line 5: armour class ("AC:%d"), effect 0x40a totalled over the
   armour base at stats+0x1b. */
int draw_armor_class(qmajik_actor far *actor)
{
    draw_image_run(shared_game_state.view_rows +
                         display_constants.panel_gap,
                     STATUS_PANEL_ARMOR_LINE);
    moveto((shared_game_state.view_rows +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height /
                              STATUS_TEXT_VERTICAL_DIVISOR +
                          STATUS_TEXT_BASELINE_OFFSET) *
                             STATUS_PANEL_ARMOR_LINE);
    sprintf(shared_message_buffer, armor_format,
            total_actor_effect(actor, QMAJIK_TAG_ARMOUR_OR_POWER,
                               actor->stats->armour_base));
    draw_game_text(display_constants.text_color, shared_message_buffer);
    return 0;
}

/* Panel line 6: mana ("MANA:%d"). */
int draw_mana(qmajik_actor far *actor)
{
    draw_image_run(shared_game_state.view_rows +
                         display_constants.panel_gap,
                     STATUS_PANEL_MANA_LINE);
    moveto((shared_game_state.view_rows +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height /
                              STATUS_TEXT_VERTICAL_DIVISOR +
                          STATUS_TEXT_BASELINE_OFFSET) *
                             STATUS_PANEL_MANA_LINE);
    sprintf(shared_message_buffer, mana_format, actor->stats->mana);
    draw_game_text(display_constants.text_color, shared_message_buffer);
    return 0;
}

/* Panel line 7: the game clock ("TIME:%u"). */
int draw_time(void)
{
    draw_image_run(shared_game_state.view_rows +
                         display_constants.panel_gap,
                     STATUS_PANEL_TIME_LINE);
    moveto((shared_game_state.view_rows +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height /
                              STATUS_TEXT_VERTICAL_DIVISOR +
                          STATUS_TEXT_BASELINE_OFFSET) *
                             STATUS_PANEL_TIME_LINE);
    sprintf(shared_message_buffer, time_format, shared_game_state.game_clock);
    draw_game_text(display_constants.text_color, shared_message_buffer);
    return 0;
}

/* Read a line of typed text at the pen position: printable keys echo
   through the shared one-character string, backspace steps back one
   character width and repaints the square from the wipe tile, and
   return or escape ends the line. */
char far *read_text_input(char far *text)
{
    register int index;
    register int cursor_y;
    int key;
    int cursor_x;

    cursor_y = gety();
    index = 0;
    text[index] = '\0';
    do {
        cursor_x = getx();
        key = read_key_code();
        switch (key) {
        case STATUS_KEY_RETURN:
        case STATUS_KEY_ESCAPE:
            text[index] = '\0';
            break;
        case STATUS_KEY_BACKSPACE:
            --index;
            if (index >= 0) {
                moveto(cursor_x - display_constants.char_width + 1,
                       cursor_y);
                putimage(getx(), cursor_y,
                         shared_game_state.view_run_image, 0);
                --text_input_state.length;
            } else {
                index = 0;
            }
            break;
        default:
            text[index] = (char)key;
            ++index;
            shared_game_state.glyph_echo.bytes[0] = (char)key;
            draw_game_text_at(display_constants.text_color,
                              cursor_x, cursor_y,
                              &shared_game_state.glyph_echo.bytes[0]);
            moveto(display_constants.char_width + cursor_x - 1,
                   cursor_y);
            ++text_input_state.length;
        }
    } while (key != STATUS_KEY_ESCAPE && key != STATUS_KEY_RETURN);
    return text;
}

/* Read one key and echo it at the pen position (escape is not echoed). */
int read_and_echo_key(void)
{
    register int cursor_x;
    register int cursor_y;
    int key;

    cursor_y = gety();
    cursor_x = getx();
    key = read_key_code();
    if (key != STATUS_KEY_ESCAPE) {
        shared_game_state.glyph_echo.bytes[0] = (char)key;
        draw_game_text_at(display_constants.text_color,
                          cursor_x, cursor_y,
                          &shared_game_state.glyph_echo.bytes[0]);
    }
    return key;
}

/* Pick a random line from rumors.h: the first line holds the rumor
   count, a d(count) roll picks how many lines to read into the buffer,
   and the last one read is decoded in place. */
char far *show_random_rumor(void)
{
    FILE *file;
    int rumor_count;
    int selected_rumor;
    int character;
    char count_text[STATUS_RUMOR_COUNT_TEXT_BYTES];
    char far *rumor_text;
    char far *default_text;
    register int index;
    register int line;

    default_text = no_rumors_text;
    file = fopen(rumors_file_name, read_mode);
    if (file == 0)
        return default_text;

    rumor_text = rumor_buffer;
    character = (--file->level >= 0)
                    ? (unsigned char)(++file->current)[-1]
                    : _fgetc(file);
    while (character == ' ')
        character = fgetc(file);

    index = 0;
    while (character != '\n') {
        count_text[index] = (char)character;
        ++index;
        character = fgetc(file);
    }
    count_text[index] = '\0';
    rumor_count = parse_number(count_text);
    selected_rumor = random_below(rumor_count);

    for (line = 0; line < selected_rumor; ++line) {
        index = 0;
        character = (--file->level >= 0)
                        ? (unsigned char)(++file->current)[-1]
                        : _fgetc(file);
        while (character != '\n') {
            rumor_buffer[index] = (char)character;
            ++index;
            character = fgetc(file);
        }
        rumor_buffer[index] = '\0';
    }
    decode_rumor(rumor_buffer);
    fclose(file);
    return rumor_text;
}

/* Parse an unsigned decimal number, or hexadecimal after "0x"; any
   other character yields zero. */
int parse_number(unsigned char far *text)
{
    register unsigned int digit;
    register unsigned int parsed_value;
    unsigned int base;

    parsed_value = 0;
    base = STATUS_DECIMAL_RADIX;
    if (text[0] == '0' && text[1] == 'x') {
        base = STATUS_HEXADECIMAL_RADIX;
        text += STATUS_HEX_PREFIX_BYTES;
    }
    while (*text != '\0') {
        digit = *text;
        if (digit > '/' && digit < ':') {
            digit -= '0';
        } else {
            digit &= QMAJIK_CLEAR_BYTE_BIT_5_MASK;
            if (digit > '@' && digit < 'G')
                digit -= STATUS_HEX_ALPHA_OFFSET;
            else
                return 0;
        }
        parsed_value *= base;
        parsed_value += digit;
        ++text;
    }
    return parsed_value;
}

/* Reading a rumor: an acting creature with base intelligence under
   fourteen fails half the time; otherwise a decoded rumor prints. */
int show_rumor_event(qmajik_actor far *actor)
{
    if (shared_game_state.focus_actor->stats->base_stats[
            QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] <
            STATUS_RUMOR_INTELLIGENCE_MINIMUM &&
        random_below(STATUS_RUMOR_FAILURE_ROLL) <
            STATUS_RUMOR_FAILURE_LIMIT) {
        write_message_line(unintelligible_text);
    } else {
        write_message_line(decoded_rumor_text);
        write_message_line(show_random_rumor());
    }
    return 0;
}

/* Undo the rumor cipher: characters at or above 'A' rotate back by
   thirteen within a fifty-eight-character band. */
int decode_rumor(char far *text)
{
    register int index;
    register int rotated_character;

    for (index = 0; text[index] != '\0'; ++index) {
        if ((unsigned char)text[index] >= 'A') {
            rotated_character = (unsigned char)text[index] - 'A';
            rotated_character = rotated_character - STATUS_RUMOR_ROTATION;
            if (rotated_character < 0)
                rotated_character = rotated_character +
                    STATUS_RUMOR_CHARACTER_BAND;
            text[index] = (char)(rotated_character + 'A');
        }
    }
    return 0;
}
/* ===== End inlined source: statusui.c ===== */

#define status_record full_status_record
/* ===== Begin inlined source: status.c ===== */
#include "qapi.h"
#include "bestaddr.h"
#include "statusui.h"
/* Full-screen monster status display and condition listing. */

/* Display setup block view (video_class - 0x971 = 0x5_1940, catalog 12). */
struct status_layout {
    char setup_head[QMAJIK_DISPLAY_SETUP_PREFIX_BYTES];
    int video_class;            /* +0x971 (0x5_22B1): 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
    char line_and_colour_words[STATUS_LAYOUT_LINE_AND_COLOUR_BYTES];
    int column_step;            /* +0x993 (0x5_22D3): pixel step per text column
                                   (the shims read this word as MESSAGE_X) */
    char character_metrics[STATUS_LAYOUT_CHARACTER_METRIC_BYTES];
    int text_colour;            /* +0x99d (0x5_22DD) */
    char colour_words[STATUS_LAYOUT_COLOUR_WORD_BYTES];
    int step_down;              /* +0x9a3 (0x5_22E3): square's pixel step down */
    char run_words[STATUS_LAYOUT_RUN_WORD_BYTES];
    int char_height;            /* +0x9a9 (0x5_22E9) */
};

/* Fifty-byte variant template (catalog 5); the name opens it. */
struct status_class {
    char far *name;
    char template_body[STATUS_TEMPLATE_BODY_BYTES];
};

/* Twelve-byte species entry (bestiary_data+0x313e): name, then the far pointer
   to the kind's variant templates. */
struct status_species_group {
    char far *species_name;
    int variant_count;          /* +0x04 */
    struct status_class far *templates; /* +0x06 */
    int group_metadata;         /* +0x0a: remaining species-group metadata */
};

/* Master variant table entry (stride 33); the name at +0x1b is the
   state's display text ("you are no longer as %s" uses the same slot). */
struct status_descriptor {
    char before_name[STATUS_DESCRIPTOR_NAME_OFFSET];
    char far *name;             /* +0x1b */
    char entry_tail[STATUS_DESCRIPTOR_TAIL_BYTES]; /* +0x1f */
};

extern unsigned char video_class;
#define species_group_table_base \
    ((unsigned char far *)&bestiary_data + STATUS_SPECIES_GROUP_TABLE_OFFSET)
extern unsigned char master_variant_table_end;
extern char far shared_message_buffer[];
#define status_layout                                          \
    (*(struct status_layout far *)                             \
          ((unsigned char far *)&video_class - \
           QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define status_species_groups \
    ((struct status_species_group far *)species_group_table_base)
#define status_descriptors \
    ((struct status_descriptor far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))


/* Draw the full-screen MONSTER STATUS sheet: the twelve stat rows as
   "cur/max" pairs, the species/type names (masked as Human townsperson
   while a creature-disguise effect holds and the hero lacks true sight
   counter, which instead strips the disguise and restores the glyph),
   level, alignment, and the CONDITION line assembled from the flag
   masks and effect kinds, wrapping at the panel edge; a hunger effect
   below the satiated threshold appends "hungry".  Waits for a key and
   clears the screen again.  maximum_or_condition_written and
   current_or_condition_row are reused scratch: the stat pair while
   listing stats, then a wrote-a-condition flag and the wrap row while
   listing conditions. */
int draw_monster_status_screen(qmajik_actor far *subject)
{
    unsigned char far *stat_bytes;
    int maximum_or_condition_written;
    int current_or_condition_row;
    unsigned int label_padding;
    int species_known;
    int flag_value;
    struct status_class far *template;
    qmajik_effect_record far *condition_effect;
    char formatted_detail[STATUS_SCRATCH_BUFFER_BYTES];
    register unsigned int stat_index;
    register int line_pad;

    cleardevice();
    draw_layered_viewport_border();
    setcolor(status_layout.text_colour);
    setfillstyle(STATUS_SOLID_FILL_PATTERN, status_layout.text_colour);

    if (status_layout.video_class == QMAJIK_EGA_VGA_VIDEO_CLASS)
        line_pad = STATUS_EGA_LINE_PADDING;
    else
        line_pad = STATUS_OTHER_LINE_PADDING;

    rectangle(
        status_layout.column_step * STATUS_TITLE_BOX_LEFT_COLUMN,
        status_layout.step_down / 2,
        status_layout.column_step * STATUS_TITLE_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_STATS_BOX_TOP_ROW);
    rectangle(
        status_layout.column_step * STATUS_STATS_BOX_LEFT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_STATS_BOX_TOP_ROW,
        status_layout.column_step * STATUS_STATS_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_STATS_BOX_BOTTOM_ROW);
    rectangle(
        status_layout.column_step * STATUS_DETAILS_BOX_LEFT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_DETAILS_BOX_TOP_ROW,
        status_layout.column_step * STATUS_DETAILS_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_DETAILS_BOX_BOTTOM_ROW);
    rectangle(
        status_layout.column_step * STATUS_PROMPT_BOX_LEFT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_PROMPT_BOX_TOP_ROW,
        status_layout.column_step * STATUS_PROMPT_BOX_RIGHT_COLUMN,
        (status_layout.char_height / 2 + line_pad) *
            STATUS_PROMPT_BOX_BOTTOM_ROW);

    moveto(status_layout.column_step * STATUS_TITLE_COLUMN,
           status_layout.step_down / 2 + line_pad);
    draw_game_text(status_layout.text_colour, status_title);
    moveto(status_layout.column_step * STATUS_STAT_HEADING_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_STAT_HEADING_ROW);
    draw_game_text(status_layout.text_colour, status_current_maximum);
    moveto(status_layout.column_step * STATUS_CONTINUE_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_CONTINUE_ROW);
    draw_game_text(status_layout.text_colour, status_continue);

    stat_bytes = (unsigned char far *)subject->stats;
    for (stat_index = 0;
         stat_index < QMAJIK_BASE_STAT_COUNT;
         ++stat_index) {
        maximum_or_condition_written = total_actor_effect(
            subject, status_attribute_keys[stat_index],
            stat_bytes[QMAJIK_BASE_STAT_COUNT]);
        for (label_padding = 0;
             label_padding < STATUS_STAT_LABEL_WIDTH - strlen(
                                status_stat_names[stat_index]);
             ++label_padding)
            formatted_detail[label_padding] = ' ';
        formatted_detail[label_padding] = 0;
        sprintf(
            shared_message_buffer, status_row_format,
            status_stat_names[stat_index], formatted_detail,
            maximum_or_condition_written, *stat_bytes);
        moveto(
            status_layout.column_step * STATUS_STAT_COLUMN,
            (status_layout.char_height / 2 + line_pad) * stat_index +
                (status_layout.char_height / 2 + line_pad) *
                    STATUS_FIRST_STAT_ROW);
        draw_game_text(status_layout.text_colour, shared_message_buffer);
        ++stat_bytes;
    }

    while (stat_index < STATUS_STAT_ROW_COUNT) {
        switch (stat_index) {
        case STATUS_ROW_TO_HIT:
            maximum_or_condition_written = subject->stats->to_hit;
            goto summed_secondary_stat;
        case STATUS_ROW_DAMAGE:
            maximum_or_condition_written = subject->stats->damage;
summed_secondary_stat:
            current_or_condition_row = total_actor_effect(
                subject, status_attribute_keys[stat_index],
                maximum_or_condition_written);
            break;
        case STATUS_ROW_HIT_POINTS:
            maximum_or_condition_written = subject->stats->maximum_hit_points;
            current_or_condition_row = subject->stats->hit_points;
            break;
        case STATUS_ROW_MANA:
            maximum_or_condition_written = subject->stats->maximum_mana;
            current_or_condition_row = subject->stats->mana;
            break;
        case STATUS_ROW_SPEED:
            maximum_or_condition_written = subject->stats->working_pace;
            current_or_condition_row = pace_after_effects(subject);
            break;
        case STATUS_ROW_SEEING:
            maximum_or_condition_written = subject->stats->stealth;
            current_or_condition_row = total_actor_effect(
                subject, QMAJIK_TAG_SEEING,
                maximum_or_condition_written);
            break;
        }

        for (label_padding = 0;
             label_padding < STATUS_STAT_LABEL_WIDTH - strlen(
                                status_stat_names[stat_index]);
             ++label_padding)
            formatted_detail[label_padding] = ' ';
        formatted_detail[label_padding] = 0;
        sprintf(
            shared_message_buffer, status_row_format,
            status_stat_names[stat_index], formatted_detail,
            current_or_condition_row, maximum_or_condition_written);
        moveto(
            status_layout.column_step * STATUS_STAT_COLUMN,
            (status_layout.char_height / 2 + line_pad) * stat_index +
                (status_layout.char_height / 2 + line_pad) *
                    STATUS_FIRST_STAT_ROW);
        draw_game_text(status_layout.text_colour, shared_message_buffer);
        ++stat_index;
    }

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_SPECIES_ROW);
    template = status_species_groups[subject->kind_index].templates;
    template += subject->variant;

species_retry:
    species_known = 1;
    if ((condition_effect = find_record_by_kind(
             subject->effects, QMAJIK_EFFECT_CREATURE_DISGUISE)) != 0) {
        if (find_record_by_kind(shared_game_state.hero->effects,
                                QMAJIK_EFFECT_TRUE_SIGHT) != 0) {
            detach_and_free_effect(subject, condition_effect);
            if (subject->kind_index == STATUS_DISGUISED_KIND_7)
                subject->glyph = STATUS_KIND_7_RESTORED_GLYPH;
            else if (subject->kind_index == STATUS_DISGUISED_KIND_8)
                subject->glyph = STATUS_KIND_8_RESTORED_GLYPH;
            goto species_retry;
        }
        species_known = 0;
        sprintf(shared_message_buffer,
                status_species_format,
                status_disguise_species);
        draw_game_text(status_layout.text_colour, shared_message_buffer);
        moveto(
            status_layout.column_step * STATUS_DETAIL_COLUMN,
            (status_layout.char_height / 2 + line_pad) *
                STATUS_TYPE_ROW);
        sprintf(shared_message_buffer,
                status_type_format,
                status_disguise_type);
    } else {
        sprintf(
            shared_message_buffer, status_species_format,
            status_species_groups[subject->kind_index].species_name);
        draw_game_text(status_layout.text_colour, shared_message_buffer);
        moveto(
            status_layout.column_step * STATUS_DETAIL_COLUMN,
            (status_layout.char_height / 2 + line_pad) *
                STATUS_TYPE_ROW);
        sprintf(shared_message_buffer,
                status_type_format, template->name);
    }
    draw_game_text(status_layout.text_colour, shared_message_buffer);

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) * STATUS_LEVEL_ROW);
    sprintf(shared_message_buffer,
            status_level_format, subject->level);
    draw_game_text(status_layout.text_colour, shared_message_buffer);

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_ALIGNMENT_ROW);
    sprintf(shared_message_buffer, status_alignment_format,
            choose_related_record(subject));
    draw_game_text(status_layout.text_colour, shared_message_buffer);

    moveto(status_layout.column_step * STATUS_DETAIL_COLUMN,
           (status_layout.char_height / 2 + line_pad) *
               STATUS_CONDITION_ROW);
    sprintf(shared_message_buffer, status_condition_label);
    if (species_known == 0)
        goto render_conditions;

    maximum_or_condition_written = 0;
    current_or_condition_row = STATUS_CONDITION_FIRST_ROW;
    for (stat_index = 0;
         stat_index < STATUS_FLAG_CONDITION_COUNT;
         ++stat_index) {
        if (stat_index < STATUS_STATE_FLAG_CONDITION_COUNT)
            flag_value = subject->state_flags &
                         status_flag_conditions[stat_index].mask;
        else
            flag_value = subject->modes &
                         status_flag_conditions[stat_index].mask;
        if (flag_value == 0)
            continue;
        strcpy(
            formatted_detail,
            status_descriptors[
                status_flag_conditions[stat_index].descriptor &
                    QMAJIK_MASTER_VARIANT_INDEX_MASK].name);
        if (strlen(shared_message_buffer) +
                strlen(formatted_detail) > STATUS_CONDITION_TEXT_COLUMNS) {
            draw_game_text(status_layout.text_colour,
                           shared_message_buffer);
            moveto(
                status_layout.column_step * STATUS_CONDITION_WRAP_COLUMN,
                (status_layout.char_height / 2 + line_pad) *
                    current_or_condition_row);
            ++current_or_condition_row;
            sprintf(shared_message_buffer,
                    status_wrapped_format, formatted_detail);
        } else {
            strcat(shared_message_buffer, formatted_detail);
            strcat(shared_message_buffer, status_comma);
        }
        maximum_or_condition_written = 1;
    }

    for (stat_index = 0;
         stat_index < STATUS_EFFECT_CONDITION_COUNT;
         ++stat_index) {
        if (status_effect_keys[stat_index] == 0)
            continue;
        if ((condition_effect = find_record_by_kind(
                 subject->effects, status_effect_keys[stat_index])) == 0)
            continue;
        if (condition_effect->magnitude == 0)
            continue;
        strcpy(
            formatted_detail,
            status_descriptors[
                status_effect_descriptors[stat_index]].name);
        if (strlen(shared_message_buffer) +
                strlen(formatted_detail) > STATUS_CONDITION_TEXT_COLUMNS) {
            draw_game_text(status_layout.text_colour,
                           shared_message_buffer);
            moveto(
                status_layout.column_step * STATUS_CONDITION_WRAP_COLUMN,
                (status_layout.char_height / 2 + line_pad) *
                    current_or_condition_row);
            ++current_or_condition_row;
            sprintf(shared_message_buffer,
                    status_wrapped_format, formatted_detail);
        } else {
            strcat(shared_message_buffer, formatted_detail);
            strcat(shared_message_buffer, status_comma);
        }
        maximum_or_condition_written = 1;
    }

    if ((condition_effect = find_record_by_kind(
             subject->effects, QMAJIK_EFFECT_HUNGER)) != 0 &&
        condition_effect->magnitude < STATUS_FULLNESS_HUNGRY_BELOW) {
        if (strlen(shared_message_buffer) +
                strlen(status_hungry) > STATUS_CONDITION_TEXT_COLUMNS) {
            draw_game_text(status_layout.text_colour,
                           shared_message_buffer);
            moveto(
                status_layout.column_step * STATUS_CONDITION_WRAP_COLUMN,
                (status_layout.char_height / 2 + line_pad) *
                    current_or_condition_row);
            ++current_or_condition_row;
            draw_game_text(status_layout.text_colour, status_hungry);
        } else {
            strcat(shared_message_buffer, status_hungry);
            draw_game_text(status_layout.text_colour,
                           shared_message_buffer);
        }
        maximum_or_condition_written = 0;
        goto wait_for_key;
    }

    if (maximum_or_condition_written == 0)
        goto wait_for_key;
    shared_message_buffer[
        strlen(shared_message_buffer) - 1] = 0;

render_conditions:
    draw_game_text(status_layout.text_colour, shared_message_buffer);

wait_for_key:
    read_and_echo_key();
    cleardevice();
    draw_layered_viewport_border();
    return 0;
}
/* ===== End inlined source: status.c ===== */
#undef status_record

/* ===== Begin inlined source: monstat.c ===== */
#include "qapi.h"
#include "viewdata.h"
#include "gstate.h"
/* Monster-status command. Recovered from MAJIK.EXE. */
/* Uppercase-S monster status action recovered from MAJIK.EXE. */

typedef qmajik_actor status_action_actor;

extern unsigned char floor_list_table;
#define status_action_map \
    ((qmajik_index_row far *)shared_game_state.grid)
#define status_action_creature_lists \
    (*(status_action_actor far * far * far *) \
          (&floor_list_table + 4U))



/* The S (monster status) action: pick a target square and require a
   visible creature there; its status screen shows when it is the hero,
   one of the hero's own (owner == hero), or the hero holds the
   Knowledge (a kind-0xa8 effect).  Afterwards the map view, panel
   lines and level heading are redrawn. */
int show_monster_status(status_action_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        actor = status_action_creature_lists[
            status_action_map[*row_pointer][*column_pointer].creature];
        if (actor == 0 ||
            find_visible_actor(shared_game_state.hero->row,
                               shared_game_state.hero->column,
                               actor->row, actor->column) == 0) {
            write_message_line(status_action_no_monster);
        } else {
            if (actor == shared_game_state.hero ||
                actor->leader == shared_game_state.hero ||
                find_record_by_kind(
                    shared_game_state.hero->effects,
                    QMAJIK_EFFECT_MONSTER_KNOWLEDGE) != 0) {
                initialize_alternate_text_layout();
                draw_monster_status_screen(actor);
                initialize_graphics_text_layout();
                redraw_map_viewport(shared_game_state.view_top,
                                    shared_game_state.view_left, 1);
                refresh_creature_panel(shared_game_state.hero);
                draw_dungeon_level_heading();
            } else {
                write_message_line(status_action_no_knowledge);
            }
        }
    }
    return 0;
}

#undef status_action_map
/* ===== End inlined source: monstat.c ===== */
/* ===== Begin inlined source: newgame.c ===== */
#include "qapi.h"
#include "viewdata.h"
#include "gstate.h"
/* New-game actor and starting-inventory setup recovered from MAJIK.EXE. */

/* Contextual name for a canonical starting-inventory item. */
typedef qmajik_item newgame_item;

extern unsigned char video_class;
extern unsigned char parley_party_slots;
extern char far shared_message_buffer[];
/* Display setup words (base 0x5_1940): message x, char height, text colour. */
#define newgame_message_x (*(int far *)(&video_class + 34U))
#define newgame_char_height (*(int far *)(&video_class + 56U))
#define newgame_text_color (*(int far *)(&video_class + 44U))
#define hero \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* Party slot array (parley.c): slot 0 carries the player, slot 1 is
   zeroed to end the list. */
#define player_actor \
    (*(qmajik_actor far * far *)(&parley_party_slots + 0U))
#define party_list_terminator \
    (*(unsigned long far *)(&parley_party_slots + 4U))



/* Show the title menu ((s)tart / escape to the exit panel), then build
   the hero: kind zero with one of sixteen starting variants, hunting
   (state bit 1) with ten turn credits, experience seeded at 50 doubled
   once per level past two (additions capped at 524288), and a pack of
   one class-2 item, four class-3 items, five random class-1 items and
   five class-1 items from the kind table - all marked identified.  The
   hero lands in the hero pointer and the first party slot. */
int setup_new_game(void)
{
    unsigned long experience_points;
    qmajik_actor far *hero_actor;
    newgame_item far *pack_item;
    register int loop_index;
    register int menu_key;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();

    moveto(newgame_message_x, newgame_char_height);
    draw_game_text(newgame_text_color, newgame_first_line);
    moveto(newgame_message_x,
           newgame_char_height * QMAJIK_TITLE_SECOND_LINE);
    draw_game_text(newgame_text_color, newgame_second_line);
    moveto(newgame_message_x,
           newgame_char_height * QMAJIK_TITLE_THIRD_LINE);
    draw_game_text(newgame_text_color, newgame_third_line);

    for (;;) {
        strcpy(shared_message_buffer, newgame_prompt);
        write_message_line(shared_message_buffer);
        menu_key = read_and_echo_key();
        switch (menu_key) {
        case QMAJIK_TITLE_ESCAPE_KEY:
            draw_six_line_panel();
            break;
        case QMAJIK_TITLE_START_KEY:
            goto create_hero;
        }
    }

create_hero:
    hero_actor = create_creature(
        QMAJIK_HERO_KIND,
        newgame_actor_variants[
            random_below(QMAJIK_HERO_VARIANT_COUNT) - 1],
        QMAJIK_HERO_FORM, QMAJIK_HERO_START_LEVEL);
    apply_all_related_records(hero_actor);
    hero_actor->state_flags |= QMAJIK_CREATURE_HUNTING;
    hero_actor->stored_moves = QMAJIK_HERO_START_MOVES;

    experience_points = QMAJIK_HERO_START_EXPERIENCE;
    for (loop_index = 0;
         loop_index < hero_actor->level - QMAJIK_HERO_EXP_LEVEL_BASE;
         ++loop_index) {
        if (experience_points < QMAJIK_HERO_EXPERIENCE_STEP)
            experience_points += experience_points;
        else
            experience_points += QMAJIK_HERO_EXPERIENCE_STEP;
    }
    hero_actor->stats->experience = experience_points;

    insert_inventory_chain(
        hero_actor,
        manufacture_item(
            QMAJIK_START_FIXED_ITEM_CLASS,
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE,
            QMAJIK_START_ITEM_LEVEL_BASE -
                random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
            QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));

    for (loop_index = 0;
         loop_index < QMAJIK_START_SECOND_ITEM_COUNT; ++loop_index) {
        insert_inventory_chain(
            hero_actor,
            manufacture_item(
                QMAJIK_START_SECOND_ITEM_CLASS,
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE,
                QMAJIK_START_ITEM_LEVEL_BASE -
                    random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));
    }

    for (loop_index = 0;
         loop_index < QMAJIK_START_COMMON_ITEM_COUNT; ++loop_index) {
        insert_inventory_chain(
            hero_actor,
            manufacture_item(
                QMAJIK_START_COMMON_ITEM_CLASS,
                random_below(QMAJIK_START_RANDOM_KIND_COUNT) - 1,
                QMAJIK_RANDOM_CHOICE,
                QMAJIK_START_ITEM_LEVEL_BASE -
                    random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));
    }

    for (loop_index = 0;
         loop_index < QMAJIK_START_COMMON_ITEM_COUNT; ++loop_index) {
        insert_inventory_chain(
            hero_actor,
            manufacture_item(
                QMAJIK_START_COMMON_ITEM_CLASS,
                newgame_item_kinds[
                    random_below(QMAJIK_NEWGAME_ITEM_KIND_COUNT) - 1],
                QMAJIK_RANDOM_CHOICE,
                QMAJIK_START_ITEM_LEVEL_BASE -
                    random_below(QMAJIK_START_ITEM_LEVEL_ROLL),
                QMAJIK_RANDOM_CHOICE, QMAJIK_RANDOM_CHOICE));
    }

    pack_item = hero_actor->inventory;
    while (pack_item != 0) {
        pack_item->flags |= QMAJIK_ITEM_IDENTIFIED;
        pack_item = pack_item->next;
    }

    hero = hero_actor;
    player_actor = hero;
    party_list_terminator = 0;
    initialize_graphics_text_layout();
    return 0;
}
/* ===== End inlined source: newgame.c ===== */
/* ===== Begin inlined source: sixpanel.c ===== */
#include "qapi.h"
#include "viewdata.h"
/* Six-line game-over/exit panel recovered from MAJIK.EXE. */

extern unsigned char video_class;
/* Display setup words (base 0x5_1940): message x, char height, text colour. */
#define panel_message_x (*(int far *)(&video_class + 34U))
#define panel_char_height (*(int far *)(&video_class + 56U))
#define panel_text_color (*(int far *)(&video_class + 44U))



/* Draw the six farewell lines, wait for a key, shut the graphics mode
   down and leave the program with exit code 1. */
void draw_six_line_panel(void)
{
    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();

    moveto(panel_message_x, panel_char_height);
    draw_game_text(panel_text_color, panel_line_one);
    moveto(panel_message_x, panel_char_height * 3);
    draw_game_text(panel_text_color, panel_line_two);
    moveto(panel_message_x, panel_char_height << 2);
    draw_game_text(panel_text_color, panel_line_three);
    moveto(panel_message_x, panel_char_height * 6);
    draw_game_text(panel_text_color, panel_line_four);
    moveto(panel_message_x, panel_char_height * 7);
    draw_game_text(panel_text_color, panel_line_five);
    moveto(panel_message_x, panel_char_height * 9);
    draw_game_text(panel_text_color, panel_line_six);

    read_key_code();
    cleardevice();
    closegraph();
    restorecrtmode();
    exit(1);
}
/* ===== End inlined source: sixpanel.c ===== */
/* ===== Begin inlined source: getpack.c ===== */
#include "qapi.h"
#include "viewdata.h"
#include "actors.h"
#include "menus.h"
/* Move a carried item from the pack. Recovered from MAJIK.EXE. */

enum get_pack_layout {
    GET_RECORD_MIDDLE_BYTES = 14,
    GET_ACTOR_HEADER_BYTES = 24,
    GET_ACTOR_VARIANT_TO_SHIELD_BYTES = 5,
    GET_ACTOR_STATE_TO_RANK_BYTES = 3,
    GET_DESCRIPTOR_NAME_TO_CATEGORIES_BYTES = 29,
    GET_DESCRIPTOR_FLAG_BYTES = 2,
    GET_DEFINITION_HEADER_BYTES = 5,
    GET_DEFINITION_TAIL_BYTES = 2,
    GET_AMOUNT_INPUT_BYTES = 8,
    GET_PACK_SUFFIX_POINTER_OFFSET = 12
};

enum get_hand_state {
    GET_HANDS_EMPTY = 0,
    GET_HANDS_RIGHT_OCCUPIED = 1,
    GET_HANDS_LEFT_OCCUPIED = 2,
    GET_HANDS_BOTH_SEPARATE = 3,
    GET_HANDS_LEFT_EQUALS_SHIELD = 4,
    GET_HANDS_RIGHT_AND_LEFT_SHIELD = 5,
    GET_HANDS_LEFT_OCCUPIED_SHIELD = 6,
    GET_HANDS_BOTH_WITH_LEFT_SHIELD = 7,
    GET_HANDS_LEFT_EQUALS_RIGHT = 8,
    GET_HANDS_RIGHT_AND_SHARED = 9,
    GET_HANDS_LEFT_AND_SHARED = 10,
    GET_HANDS_BOTH_SHARED = 11,
    GET_HANDS_LEFT_SHIELD_AND_SHARED = 12,
    GET_HANDS_RIGHT_SHIELD_SHARED = 13,
    GET_HANDS_LEFT_SHIELD_SHARED = 14,
    GET_HANDS_ALL_RELATIONS = 15
};

#define GET_HAND_RIGHT_OCCUPIED_BIT 0x01
#define GET_HAND_LEFT_OCCUPIED_BIT 0x02
#define GET_HAND_LEFT_IS_SHIELD_BIT 0x04
#define GET_HANDS_SHARE_ITEM_BIT 0x08
#define GET_TWO_HANDED_CATEGORY 0x0800

/* Effect record view; the magnitude holds the quantity. */
struct get_record {
    struct get_record far *next;
    char record_middle[GET_RECORD_MIDDLE_BYTES];
    int magnitude;              /* +0x12 */
};

/* 33-byte variant descriptor; the categories word carries the
   two-handed bit (0x800). */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char item_definition_data;
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern char far shared_message_buffer[];
extern char far *pack_suffix;
extern int far menu_list_count;
extern unsigned char far menu_display_data;
/* " is put in the pack." caption (menu_display_data+12) and the text-list count. */
#define pack_suffix (*(char far * far *)(&menu_display_data + GET_PACK_SUFFIX_POINTER_OFFSET))
#define menu_list_count QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)



/* The G (get from pack) action: list the unburied pack items, let the
   player pick one and possibly split a stacked quantity, then put it in
   a hand.  hand_state sums 1 right hand full, 2 left full, 4 left is
   the shield arm's item, 8 left equals right; two-handed items
   (categories bit 0x800) empty both hands first.  A displaced item's
   kind-0x3eb handlers may veto letting go (the take is undone); the
   clone of a split stack runs its kind-0x3f0 arrival actions and the
   taken item its kind-0x3ec actions.  Taking costs one action's worth
   of turn credit. */
int get_item_from_pack(qmajik_actor far *actor)
{
    qmajik_item far *selected;
    qmajik_item far *copy;
    qmajik_equipped_hands far *hands;
    struct get_record far *amount_record;
    qmajik_item_variant far *descriptor;
    char input[GET_AMOUNT_INPUT_BYTES];
    register int hand_state;
    register int amount;

#define SELECTED ((qmajik_item far *)selected)

    if (actor->equipment_slots == 0) {
        write_message_line(get_no_hands);
        return 0;
    }

    if ((selected = actor->inventory) == 0)
        goto nothing_in_pack;
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(get_while_flying);
        return 0;
    }

    clear_screen_entries();
    while (selected != 0) {
        if ((SELECTED->flags & QMAJIK_ITEM_IN_PILE) == 0)
            add_text_list_entry(SELECTED, 0);
        while (SELECTED->next != 0 &&
               (SELECTED->flags & QMAJIK_ITEM_CHAINED) != 0)
            selected = SELECTED->next;
        if (selected != 0)
            selected = SELECTED->next;
    }
    if (menu_list_count == 0) {
nothing_in_pack:
        write_message_line(get_nothing_in_pack);
        return 0;
    }

    selected = select_menu_list_record(get_prompt, 1);
    if (selected == 0)
        goto nothing_removed;

    amount = 1;
    if ((amount_record = find_record_by_kind(
             SELECTED->effects, QMAJIK_EFFECT_QUANTITY)) != 0 &&
        amount_record->magnitude > 1) {
        write_message_line(format_item_display_name(SELECTED));
        sprintf(shared_message_buffer, get_amount_prompt,
                       amount_record->magnitude);
        write_message_line(shared_message_buffer);
        read_text_input(input);
        amount = atol(input);
        if (amount == 0) {
            write_message_line(get_nothing_taken);
            return 0;
        }
    }

    hands = (qmajik_equipped_hands far *)actor->equipment_slots;
    descriptor =
        definition_groups[SELECTED->item_class][SELECTED->kind]
            .variants;
    descriptor = descriptor + SELECTED->variant;

    hand_state = GET_HANDS_EMPTY;
    if (hands->right_hand != 0)
        hand_state += GET_HAND_RIGHT_OCCUPIED_BIT;
    if (hands->left_hand != 0)
        hand_state += GET_HAND_LEFT_OCCUPIED_BIT;
    if (hands->left_hand == hands->shield_arm)
        hand_state += GET_HAND_LEFT_IS_SHIELD_BIT;
    if (hands->left_hand == hands->right_hand)
        hand_state += GET_HANDS_SHARE_ITEM_BIT;

    if (amount_record != 0 && amount_record->magnitude > amount) {
        /* split the stack: the clone leaves the pack with the amount */
        copy = clone_object_record(SELECTED);
        copy->row = actor->row;
        copy->column = actor->column;
        run_tag_items(copy, QMAJIK_TAG_ENTITY_ARRIVAL);
        amount_record->magnitude -= amount;
        if ((amount_record = find_record_by_kind(
                 copy->effects, QMAJIK_EFFECT_QUANTITY)) != 0) {
            if (amount > 1)
                amount_record->magnitude = amount;
            else
                detach_and_free_object_run(copy, amount_record);
        }
        selected = copy;
    } else if (unlink_actor_node(actor, SELECTED) != 0) {
        report_cell_group_failure(get_error_one);
    }

    if ((descriptor->categories & GET_TWO_HANDED_CATEGORY) != 0) {
        if (hand_state == GET_HANDS_RIGHT_AND_SHARED ||
            hand_state == GET_HANDS_LEFT_AND_SHARED ||
            hand_state == GET_HANDS_RIGHT_SHIELD_SHARED ||
            hand_state == GET_HANDS_LEFT_SHIELD_SHARED ||
            hand_state == GET_HANDS_ALL_RELATIONS)
            report_cell_group_failure(get_error_two);

        strcpy(shared_message_buffer, get_article);
        strcat(shared_message_buffer, format_item_display_name(SELECTED));
        strcat(shared_message_buffer, get_two_hands);
        write_message_line(shared_message_buffer);

        if (hand_state == GET_HANDS_RIGHT_OCCUPIED ||
            hand_state == GET_HANDS_BOTH_SEPARATE ||
            hand_state == GET_HANDS_RIGHT_AND_LEFT_SHIELD ||
            hand_state == GET_HANDS_BOTH_SHARED) {
            if (run_tag_items(hands->right_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->right_hand);
            strcpy(shared_message_buffer, get_article);
            strcat(shared_message_buffer,
                        format_item_display_name(hands->right_hand));
            strcat(shared_message_buffer, pack_suffix);
            write_message_line(shared_message_buffer);
        }
        if (hand_state == GET_HANDS_LEFT_OCCUPIED ||
            hand_state == GET_HANDS_BOTH_SEPARATE) {
            if (run_tag_items(hands->left_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->left_hand);
            strcpy(shared_message_buffer, get_article);
            strcat(shared_message_buffer,
                        format_item_display_name(hands->left_hand));
            strcat(shared_message_buffer, pack_suffix);
            write_message_line(shared_message_buffer);
        }
        if (hand_state == GET_HANDS_LEFT_OCCUPIED_SHIELD ||
            hand_state == GET_HANDS_BOTH_WITH_LEFT_SHIELD) {
            strcpy(shared_message_buffer, get_remove_prefix);
            strcat(shared_message_buffer,
                        format_item_display_name(hands->shield_arm));
            strcat(shared_message_buffer, get_remove_suffix);
            write_message_line(shared_message_buffer);
            insert_inventory_chain(actor, SELECTED);
            return 0;
        }
        hands->left_hand = SELECTED;
        hands->right_hand = SELECTED;
        goto item_taken;
    }

    if (hand_state == GET_HANDS_RIGHT_AND_SHARED ||
        hand_state == GET_HANDS_LEFT_AND_SHARED ||
        hand_state == GET_HANDS_RIGHT_SHIELD_SHARED ||
        hand_state == GET_HANDS_LEFT_SHIELD_SHARED ||
        hand_state == GET_HANDS_ALL_RELATIONS)
        report_cell_group_failure(get_error_three);

    if (hand_state == GET_HANDS_RIGHT_OCCUPIED ||
        hand_state == GET_HANDS_RIGHT_AND_LEFT_SHIELD)
        hands->left_hand = SELECTED;
    if (hand_state == GET_HANDS_EMPTY ||
        hand_state == GET_HANDS_LEFT_OCCUPIED ||
        hand_state == GET_HANDS_LEFT_EQUALS_SHIELD ||
        hand_state == GET_HANDS_LEFT_OCCUPIED_SHIELD ||
        hand_state == GET_HANDS_LEFT_EQUALS_RIGHT ||
        hand_state == GET_HANDS_LEFT_SHIELD_AND_SHARED)
        hands->right_hand = SELECTED;

    if (hand_state == GET_HANDS_BOTH_WITH_LEFT_SHIELD) {
        if (run_tag_items(hands->right_hand, QMAJIK_TAG_FASTENED_ITEM) != 0)
            goto restore_selected;
        insert_inventory_chain(actor, hands->right_hand);
        strcpy(shared_message_buffer, get_article);
        strcat(shared_message_buffer,
                    format_item_display_name(hands->right_hand));
        strcat(shared_message_buffer, pack_suffix);
        write_message_line(shared_message_buffer);
        hands->right_hand = SELECTED;
    }

    if (hand_state == GET_HANDS_BOTH_SEPARATE) {
        write_message_line(get_which_hand);
        copy = select_held_item_by_category(actor, 0);
        if (hands->right_hand == copy) {
            if (run_tag_items(hands->right_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->right_hand);
            strcpy(shared_message_buffer, get_article);
            strcat(shared_message_buffer,
                        format_item_display_name(hands->right_hand));
            strcat(shared_message_buffer, pack_suffix);
            write_message_line(shared_message_buffer);
            hands->right_hand = SELECTED;
        } else if (hands->left_hand == copy) {
            if (run_tag_items(hands->left_hand,
                                            QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto restore_selected;
            insert_inventory_chain(actor, hands->left_hand);
            strcpy(shared_message_buffer, get_article);
            strcat(shared_message_buffer,
                        format_item_display_name(hands->left_hand));
            strcat(shared_message_buffer, pack_suffix);
            write_message_line(shared_message_buffer);
            hands->left_hand = SELECTED;
        } else {
            insert_inventory_chain(actor, SELECTED);
            write_message_line(get_aborted);
            return 0;
        }
    }

    if (hand_state == GET_HANDS_BOTH_SHARED) {
        if (run_tag_items(hands->left_hand, QMAJIK_TAG_FASTENED_ITEM) != 0) {
restore_selected:
            insert_inventory_chain(actor, SELECTED);
            goto action_finished;
        }
        insert_inventory_chain(actor, hands->left_hand);
        strcpy(shared_message_buffer, get_article);
        strcat(shared_message_buffer,
                    format_item_display_name(hands->left_hand));
        strcat(shared_message_buffer, pack_suffix);
        write_message_line(shared_message_buffer);
        hands->right_hand = SELECTED;
        hands->left_hand = 0;
    }

item_taken:
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    strcpy(shared_message_buffer, get_article);
    strcat(shared_message_buffer, format_item_display_name(SELECTED));
    strcat(shared_message_buffer, get_taken_suffix);
    write_message_line(shared_message_buffer);
    SELECTED->row = actor->row;
    SELECTED->column = actor->column;
    walk_mutating_effects(SELECTED, QMAJIK_TAG_ON_PICK_UP);

action_finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;

nothing_removed:
    write_message_line(get_nothing_removed);
    return 0;

#undef SELECTED
}

#undef pack_suffix
#undef menu_list_count
#undef definition_groups
/* ===== End inlined source: getpack.c ===== */
