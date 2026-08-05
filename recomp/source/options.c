#include "qapi.h"
#include "qconst.h"
/* Game-options command. Recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
extern unsigned char command_message_data;
/* The option word at the head of the cast-command block (command_message_data,
   flat 0x4BA10). */
#define default_spellcast_option (*(int far *)&command_message_data)
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern unsigned int read_key_code(void);
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif
#ifndef __clang__
extern int clear_message_area(void);
#endif
#ifndef __clang__
extern int strcpy(char far *buffer, char far *text);
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern unsigned int near option_flash_rate;
extern int near option_dwell_rate;
extern int near option_scroll_early;
extern int near option_sound_enabled;
extern int near option_pictures_enabled;
#else
unsigned int option_flash_rate = 2000;
int option_dwell_rate = 2000;
int option_scroll_early;
int option_sound_enabled = 1;
int option_pictures_enabled = 1;
#endif

static char option_message_prompt[] =
    "toggle message screen type? (y/n)";
static char option_flash_prompt[] = "set flashrate? (y/n)";
static char option_flash_format[] = "flashrate is %u";
static char option_flash_keys[] =
    "upkey for slower, downkey for faster flash <esc>";
static char option_dwell_prompt[] = "set dwellrate? (y/n)";
static char option_dwell_format[] = "dwellrate is %u";
static char option_dwell_keys[] =
    "upkey for longer, downkey for shorter dwell <esc>";
static char option_spell_off[] = "default spellcast level is OFF";
static char option_spell_on[] = "default spellcast level is ON";
static char option_spell_prompt[] = "toggle spellcast option? (y/n)";
static char option_sound_on[] = "Sound is ON. ";
static char option_sound_off[] = "Sound is OFF. ";
static char option_sound_prompt[] = "Toggle Sound? (y/n)";
static char option_pictures_on[] = "Pictures are ON. ";
static char option_pictures_off[] = "Pictures are OFF. ";
static char option_pictures_prompt[] = "Toggle Pictures? (y/n)";
static char option_done[] = "option set done";

/*
 * The uppercase-O options command: walk the message-screen, flash-
 * rate, dwell-rate, spellcast, sound, and pictures settings, each
 * behind a y/n prompt; escape leaves early.  Up/down arrows step the two
 * rates by a thousand.
 */
int open_options_menu(void far *actor)
{
    register int key;

    (void)actor;
    write_message_line(option_message_prompt);
    key = read_key_code();
    if (key == 'y')
        option_scroll_early = 1 - option_scroll_early;
    else if (key == 27)
        return 0;

    clear_message_area();
    write_message_line(option_flash_prompt);
    key = read_key_code();
    if (key == 'y') {
        goto show_flash_rate;
read_flash_rate:
        write_message_line(option_flash_keys);
        key = read_key_code();
        switch (key) {
        case QMAJIK_KEY_UP:
            option_flash_rate += 1000;
            break;
        case QMAJIK_KEY_DOWN:
            option_flash_rate -= 1000;
            break;
        }
show_flash_rate:
        sprintf(shared_message_buffer, option_flash_format,
                option_flash_rate);
        write_message_line(shared_message_buffer);
        if (key != 27)
            goto read_flash_rate;
    } else if (key == 27) {
        return 0;
    }

    write_message_line(option_dwell_prompt);
    key = read_key_code();
    if (key == 'y') {
        goto show_dwell_rate;
read_dwell_rate:
        write_message_line(option_dwell_keys);
        key = read_key_code();
        switch (key) {
        case QMAJIK_KEY_UP:
            option_dwell_rate += 1000;
            break;
        case QMAJIK_KEY_DOWN:
            option_dwell_rate -= 1000;
            break;
        }
show_dwell_rate:
        sprintf(shared_message_buffer, option_dwell_format,
                option_dwell_rate);
        write_message_line(shared_message_buffer);
        if (key != 27)
            goto read_dwell_rate;
    } else if (key == 27) {
        return 0;
    }

    if (default_spellcast_option != 0)
        write_message_line(option_spell_off);
    else
        write_message_line(option_spell_on);
    write_message_line(option_spell_prompt);
    key = read_key_code();
    if (key == 'y')
        default_spellcast_option = 1 - default_spellcast_option;
    else if (key == 27)
        return 0;

    /* The original overwrites the ON/OFF text with the prompt before
       anything is shown; the same happens for pictures below. */
    if (option_sound_enabled != 0)
        strcpy(shared_message_buffer, option_sound_on);
    else
        strcpy(shared_message_buffer, option_sound_off);
    strcpy(shared_message_buffer, option_sound_prompt);
    write_message_line(shared_message_buffer);
    key = read_and_echo_key();
    if (key == 'y')
        option_sound_enabled = 1 - option_sound_enabled;
    else if (key == 27)
        return 0;

    if (option_pictures_enabled != 0)
        strcpy(shared_message_buffer, option_pictures_on);
    else
        strcpy(shared_message_buffer, option_pictures_off);
    strcpy(shared_message_buffer, option_pictures_prompt);
    write_message_line(shared_message_buffer);
    key = read_and_echo_key();
    if (key == 'y')
        option_pictures_enabled = 1 - option_pictures_enabled;
    write_message_line(option_done);
    return 0;
}
