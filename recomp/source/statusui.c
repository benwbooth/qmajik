#include "gstate.h"
/* Status-panel and text-input helpers recovered from MAJIK.EXE. */

/* Turbo C's own FILE layout, spelled out for the buffered reads below. */
typedef struct file_record {
    short level;
    unsigned flags;
    char descriptor;
    unsigned char hold;
    short buffer_size;
    unsigned char far *buffer;
    unsigned char far *current;
    unsigned temporary;
    short token;
} FILE;

extern FILE far *fopen(char far *path, char far *mode);
extern int _fgetc(FILE far *file);
extern int fgetc(FILE far *file);
extern int fclose(FILE far *file);

struct actor_record;

/* Game-state block view (catalog 11). */
struct shared_panel_record {
    char before_view_height[0x0e];
    int view_height;            /* +0x0e: the panel column starts past it */
    char between_height_and_echo[0x50];
    char echo_char;             /* +0x60: the one-character string glyphs are
                                   drawn through; the key echo parks its
                                   character here */
    char messages_and_pointers[0x9f];
    void far *wipe_tile;        /* +0x100: saved square image the backspace
                                   restores (catalog RUN_IMAGE/WIPE_TILE) */
    char region_grid_and_view[0x1a];
    unsigned int game_clock;    /* +0x11e: the turn counter ("TIME:%u") */
    char level_events_messages[0x15];
    struct actor_record far *acting_creature;   /* +0x135 */
};

/* Display setup block view (display_mode - 0x971 = 0x5_1940, catalog 12). */
struct display_constants_record {
    char before_panel_gap[0x0e];
    int panel_gap;              /* +0x0e (0x5_194E) */
    char setup_middle[0x97b];
    unsigned int step_across;   /* +0x98b (0x5_22CB): square's pixel step across */
    char message_x_words[8];
    int char_width;             /* +0x995 (0x5_22D5): measured from "A" */
    char colour_words[6];
    int text_color;             /* +0x99d (0x5_22DD) */
    char more_colour_words[0x0a];
    int char_height;            /* +0x9a9 (0x5_22E9) */
};

/* 28-byte stats block view (catalog 4); base stats sit at +0x06..+0x0b
   in the status panel's order (strength..charisma). */
struct status_record {
    unsigned char stat_copy[6];         /* +0x00: working copies */
    unsigned char strength_base;        /* +0x06 */
    unsigned char dexterity_base;       /* +0x07 */
    unsigned char constitution_base;    /* +0x08 */
    unsigned char intelligence_base;    /* +0x09: the rumor reader's literacy gate */
    unsigned char wisdom_base;          /* +0x0a */
    unsigned char charisma_base;        /* +0x0b */
    unsigned char to_hit;               /* +0x0c */
    unsigned char damage;               /* +0x0d */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: the panel's hits line */
    unsigned char morale;               /* +0x12 */
    unsigned char mana;                 /* +0x13: the panel's mana line */
    unsigned long experience;           /* +0x14: the panel's "EPS" line */
    unsigned char pace_now;             /* +0x18 */
    unsigned char pace;                 /* +0x19 */
    unsigned char seeing;               /* +0x1a: the status screen's "seeing" byte */
    unsigned char armor_base;           /* +0x1b: the panel's armour line */
};

/* Creature record view: stats pointer and level byte. */
struct actor_record {
    char record_head[0x14];
    struct status_record far *status;   /* +0x14 */
    char pack_slots_moves[0x10];        /* +0x18..+0x27 */
    unsigned char level;                /* +0x28 */
};

/* Text-input bookkeeping in the nd001a block; only the running length
   at +0x14 is touched. */
struct text_input_state_record {
    char undecoded[0x14];
    int length;
};

extern unsigned char display_mode;
extern unsigned char nd001a;
extern char far shared_message_buffer[];
#define shared_panel \
    (*(struct shared_panel_record far *)QMAJIK_GAME_DATA_BASE)
#define display_constants                                      \
    (*(struct display_constants_record far *)                  \
          ((unsigned char far *)&display_mode - 2417U))
#define text_input_state \
    (*(struct text_input_state_record far *)&nd001a)
#define message_buffer shared_message_buffer
extern void draw_repeated_cell(int column, int count);
extern void moveto(int x, int y);
extern void sprintf(char far *destination, char far *format, ...);
extern void draw_game_text(int color, char far *message);
extern int total_actor_effect(struct actor_record far *actor,
                              int effect_kind, int base);
extern int gety(void);
extern int getx(void);
extern int read_key_code(void);
extern void draw_game_text_at(int color, int x, int y, char far *text);
extern void putimage(int x, int y, void far *saved, int zero);
extern int write_message_line(char far *message);
extern int parse_number(unsigned char far *text);
extern int decode_rumor(char far *text);

#ifndef QMAJIK_C38740_DATA_OWNER
char rumor_buffer[123] = {0};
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
int draw_hit_points(struct actor_record far *actor)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     2);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height / 2 + 5) * 2);
    sprintf(message_buffer, hit_points_format,
            actor->status->hit_points);
    draw_game_text(display_constants.text_color, message_buffer);
    return 0;
}

/* Panel line 3: experience points ("EPS:%lu" - the stats dword at +0x14). */
int draw_energy_points(struct actor_record far *actor)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     3);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height / 2 + 5) * 3);
    sprintf(message_buffer, energy_points_format,
            actor->status->experience);
    draw_game_text(display_constants.text_color, message_buffer);
    return 0;
}

/* Panel line 4: the creature's level ("LEV:%d"). */
int draw_level(struct actor_record far *actor)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     4);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height / 2 + 5) * 4);
    sprintf(message_buffer, level_format, actor->level);
    draw_game_text(display_constants.text_color, message_buffer);
    return 0;
}

/* Panel line 5: armour class ("AC:%d"), effect 0x40a totalled over the
   armour base at stats+0x1b. */
int draw_armor_class(struct actor_record far *actor)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     5);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height / 2 + 5) * 5);
    sprintf(message_buffer, armor_format,
            total_actor_effect(actor, 0x40a,
                               actor->status->armor_base));
    draw_game_text(display_constants.text_color, message_buffer);
    return 0;
}

/* Panel line 6: mana ("MANA:%d"). */
int draw_mana(struct actor_record far *actor)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     6);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height / 2 + 5) * 6);
    sprintf(message_buffer, mana_format, actor->status->mana);
    draw_game_text(display_constants.text_color, message_buffer);
    return 0;
}

/* Panel line 7: the game clock ("TIME:%u"). */
int draw_time(struct actor_record far *actor)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     7);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         (display_constants.char_height / 2 + 5) * 7);
    sprintf(message_buffer, time_format, shared_panel.game_clock);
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
        case 0x0d:
        case 0x1b:
            text[index] = '\0';
            break;
        case 8:
            --index;
            if (index >= 0) {
                moveto(cursor_x - display_constants.char_width + 1,
                       cursor_y);
                putimage(getx(), cursor_y,
                         shared_panel.wipe_tile, 0);
                --text_input_state.length;
            } else {
                index = 0;
            }
            break;
        default:
            text[index] = (char)key;
            ++index;
            shared_panel.echo_char = (char)key;
            draw_game_text_at(display_constants.text_color,
                              cursor_x, cursor_y,
                              &shared_panel.echo_char);
            moveto(display_constants.char_width + cursor_x - 1,
                   cursor_y);
            ++text_input_state.length;
        }
    } while (key != 0x1b && key != 0x0d);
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
    if (key != 0x1b) {
        shared_panel.echo_char = (char)key;
        draw_game_text_at(display_constants.text_color,
                          cursor_x, cursor_y,
                          &shared_panel.echo_char);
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
    char count_text[8];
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
    register unsigned int result;
    unsigned int base;

    result = 0;
    base = 10;
    if (text[0] == '0' && text[1] == 'x') {
        base = 16;
        text += 2;
    }
    while (*text != '\0') {
        digit = *text;
        if (digit > 0x2f && digit < 0x3a) {
            digit -= 0x30;
        } else {
            digit &= 0xdf;
            if (digit > 0x40 && digit < 0x47)
                digit -= 0x37;
            else
                return 0;
        }
        result *= base;
        result += digit;
        ++text;
    }
    return result;
}

/* Reading a rumor: an acting creature with base intelligence under
   fourteen fails half the time; otherwise a decoded rumor prints. */
int show_rumor_event(struct actor_record far *actor)
{
    if (shared_panel.acting_creature->status->intelligence_base < 14 &&
        random_below(20) < 10) {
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
    register int value;

    for (index = 0; text[index] != '\0'; ++index) {
        if ((unsigned char)text[index] >= 'A') {
            value = (unsigned char)text[index] - 'A';
            value = value - 13;
            if (value < 0)
                value = value + 58;
            text[index] = (char)(value + 'A');
        }
    }
    return 0;
}
