#include "qapi.h"
/* Keyboard-command help screen recovered from MAJIK.EXE (MAJIK+0x5C40). */

enum help_screen_layout {
    HELP_ENTRY_COUNT = 36,
    HELP_ENTRY_COLUMN_COUNT = 2,
    HELP_TITLE_COLUMN = 20,
    HELP_LEFT_COLUMN = 6,
    HELP_RIGHT_COLUMN = 32,
    HELP_CHARACTER_HEIGHT_DIVISOR = 2,
    HELP_LINE_TOP_PADDING = 5,
    HELP_ENTRY_TOP_ROW = 2,
    HELP_CONTINUE_ROW = 21,
    HELP_REDRAW_MODE = 1,
    HELP_TITLE_DATA_OFFSET = 978,
    HELP_ENTRIES_DATA_OFFSET = 110
};

#define HELP_STEP_DOWN_DISPLAY_OFFSET 50U
#define HELP_CHAR_WIDTH_DISPLAY_OFFSET 34U
#define HELP_TEXT_COLOUR_DISPLAY_OFFSET 44U
#define HELP_CHAR_HEIGHT_DISPLAY_OFFSET 56U

#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#include "majik.h"
#endif

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

/* Presentation-context metrics (recomp/NAMING-catalog.md section 12). */
#define help_step_down \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_STEP_DOWN_DISPLAY_OFFSET))
#define help_char_width \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_CHAR_WIDTH_DISPLAY_OFFSET))
#define help_text_color \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_TEXT_COLOUR_DISPLAY_OFFSET))
#define help_char_height \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_CHAR_HEIGHT_DISPLAY_OFFSET))

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define help_view_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_TOP_OFFSET))
#define help_view_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_LEFT_OFFSET))
#define help_hero \
    (*(void far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_HERO_POINTER_OFFSET))
#define help_title \
    ((char near *)QMAJIK_GAME_DATA_ADDRESS(HELP_TITLE_DATA_OFFSET))
#define help_entries \
    (*(char far * near (*)[HELP_ENTRY_COUNT]) \
         QMAJIK_GAME_DATA_ADDRESS(HELP_ENTRIES_DATA_OFFSET))
#else
int help_view_top;               /* 0x40684: first map row the view shows */
int help_view_left;              /* 0x40686: first map column shown */
void far *help_hero;             /* 0x406B3: the hero */
char help_title[] = "MAJIK Command Summary";
char far *help_entries[HELP_ENTRY_COUNT]; /* 0x405DE: command strings */
#endif

#ifndef __clang__
extern int initialize_alternate_text_layout(void);
#endif
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#ifndef __clang__
extern void cleardevice(void);
#endif
#endif
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif
#ifndef __clang__
extern int initialize_graphics_text_layout(void);
#endif
#ifndef __clang__
extern int draw_dungeon_level_heading(void);
#endif

/* Draws the two-column command summary over the play field, waits for a
   key, then rebuilds the map view and the panel. */
int help_screen(invocation_key)
int invocation_key;
{
    register int index;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    moveto(help_char_width * HELP_TITLE_COLUMN, help_step_down);
    draw_game_text(help_text_color, help_title);
    for (index = 0;
         index < HELP_ENTRY_COUNT;
         index += HELP_ENTRY_COLUMN_COUNT) {
        moveto(help_char_width * HELP_LEFT_COLUMN,
               help_char_height * index / HELP_ENTRY_COLUMN_COUNT +
                   (help_char_height / HELP_CHARACTER_HEIGHT_DIVISOR +
                    HELP_LINE_TOP_PADDING) * HELP_ENTRY_TOP_ROW);
        draw_game_text(help_text_color, help_entries[index]);
        moveto(help_char_width * HELP_RIGHT_COLUMN,
               help_char_height * index / HELP_ENTRY_COLUMN_COUNT +
                   (help_char_height / HELP_CHARACTER_HEIGHT_DIVISOR +
                    HELP_LINE_TOP_PADDING) * HELP_ENTRY_TOP_ROW);
        draw_game_text(help_text_color, help_entries[index + 1]);
    }
    moveto(help_char_width * HELP_TITLE_COLUMN,
           (help_char_height / HELP_CHARACTER_HEIGHT_DIVISOR +
            HELP_LINE_TOP_PADDING) * HELP_CONTINUE_ROW);
    read_and_echo_key();
    initialize_graphics_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    redraw_map_viewport(help_view_top, help_view_left, HELP_REDRAW_MODE);
    refresh_creature_panel(help_hero);
    draw_dungeon_level_heading();
    return 0;
}
