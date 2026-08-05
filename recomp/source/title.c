#include "qapi.h"
#include "qconst.h"
/* Title/information screen recovered from MAJIK.EXE. */

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near message_x;
extern int near text_colour;
extern int near char_height;
#define title_origin_x message_x
#define title_text_color text_colour
#define title_line_height char_height
#else
int title_origin_x;
int title_text_color;
int title_line_height;
#endif

#ifndef __clang__
extern void cleardevice(void);
#endif
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
#define draw_title_art draw_layered_viewport_border
#define draw_title_text draw_game_text
#else
#ifndef __clang__
extern void draw_title_art(void);
#endif
#ifndef __clang__
extern void draw_title_text(int color, char far *text);
#endif
#endif
#ifndef __clang__
extern void moveto(int x, int y);
#endif
#ifndef __clang__
extern int bioskey(int mode);
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect event);
#endif
#ifndef __clang__
extern unsigned int read_key_code(void);
#endif

static char video_mode_line[] = "VGA STD 640x480";
static char alternate_mode_line[] = "CGA AND EGA HI ONLY";
static char copyright_line[] = "  MAJIK (c) copyright 1990/1991";
static char rights_line[] = "  all rights reserved";
static char company_line[] = "  NEUROSPORT (tm)";
static char address_line[] = "  4206 Scott Dr.";
static char city_line[] = "  Rowlett, TX";
/* The trailing 'E' doubles as the text-height sample in graphbuf.c
   and textinit.c. */
static char continue_line[] = "HIT ANY KEY TO CONTINUE";

/*
 * The mode/copyright screen: border art, the supported-modes lines,
 * the NEUROSPORT copyright block, then wait for a key while replaying
 * sound effect 18.
 */
int show_title_information(void)
{
    cleardevice();
    draw_title_art();

    moveto(title_origin_x, title_line_height * 6);
    draw_title_text(title_text_color, video_mode_line);
    moveto(title_origin_x, title_line_height * 7);
    draw_title_text(title_text_color, alternate_mode_line);
    moveto(title_origin_x, title_line_height * 9);
    draw_title_text(title_text_color, copyright_line);
    moveto(title_origin_x, title_line_height * 10);
    draw_title_text(title_text_color, rights_line);
    moveto(title_origin_x, title_line_height * 11);
    draw_title_text(title_text_color, company_line);
    moveto(title_origin_x, title_line_height * 12);
    draw_title_text(title_text_color, address_line);
    moveto(title_origin_x, title_line_height * 13);
    draw_title_text(title_text_color, city_line);
    moveto(title_origin_x, title_line_height * 15);
    draw_title_text(title_text_color, continue_line);

    while (bioskey(1) == 0)
        play_sound_effect(QMAJIK_SOUND_PATTERN_NOISE);
    read_key_code();
    return 0;
}
