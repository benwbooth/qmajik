#include "qapi.h"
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

#ifdef __clang__
#include "fileapi.h"
#endif

#ifndef __clang__
extern FILE far *fopen(char far *path, char far *mode);
#endif
#ifndef __clang__
extern int _fgetc(FILE far *file);
#endif
#ifndef __clang__
extern int fgetc(FILE far *file);
#endif
#ifndef __clang__
extern int fclose(FILE far *file);
#endif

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
extern unsigned char map_runtime_data;
extern char far shared_message_buffer[];
#define display_constants                                      \
    (*(struct display_constants_record far *)                  \
          ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define text_input_state \
    (*(struct text_input_state_record far *)&map_runtime_data)
#define message_buffer shared_message_buffer
#ifndef __clang__
extern void draw_image_run(int column, int count);
#endif
#ifndef __clang__
extern void moveto(int x, int y);
#endif
#ifndef __clang__
extern void sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern void draw_game_text(int color, char far *message);
#endif
#ifndef __clang__
extern int total_actor_effect(qmajik_actor far *actor,
                              int effect_kind, int base);
#endif
#ifndef __clang__
extern int gety(void);
#endif
#ifndef __clang__
extern int getx(void);
#endif
#ifndef __clang__
extern int read_key_code(void);
#endif
#ifndef __clang__
extern void draw_game_text_at(int color, int x, int y, char far *text);
#endif
#ifndef __clang__
extern void putimage(int x, int y, void far *saved, int zero);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int parse_number(unsigned char far *text);
#endif
#ifndef __clang__
extern int decode_rumor(char far *text);
#endif

#ifndef QMAJIK_STATUS_VIEW_DATA_OWNER
char rumor_buffer[STATUS_RUMOR_BUFFER_BYTES] = {0};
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
#endif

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
    sprintf(message_buffer, hit_points_format,
            actor->stats->hit_points);
    draw_game_text(display_constants.text_color, message_buffer);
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
    sprintf(message_buffer, energy_points_format,
            actor->stats->experience);
    draw_game_text(display_constants.text_color, message_buffer);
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
    sprintf(message_buffer, level_format, actor->level);
    draw_game_text(display_constants.text_color, message_buffer);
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
    sprintf(message_buffer, armor_format,
            total_actor_effect(actor, QMAJIK_TAG_ARMOUR_OR_POWER,
                               actor->stats->armour_base));
    draw_game_text(display_constants.text_color, message_buffer);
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
    sprintf(message_buffer, mana_format, actor->stats->mana);
    draw_game_text(display_constants.text_color, message_buffer);
    return 0;
}

/* Panel line 7: the game clock ("TIME:%u"). */
int draw_time(qmajik_actor far *actor)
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
    sprintf(message_buffer, time_format, shared_game_state.game_clock);
    draw_game_text(display_constants.text_color, message_buffer);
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
