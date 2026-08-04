#include "gstate.h"
/* Dungeon-level heading renderer recovered from MAJIK.EXE. */

/* Game-state block view (catalog 11): the view height in squares at
   +0x0e and the dungeon level at +0x120. */
struct shared_panel_record {
    char before_view_height[0x0e];
    int view_height;            /* +0x0e: the panel column starts past it */
    char between_height_and_level[0x110];
    int dungeon_level;          /* +0x120: "DunLev %d" */
};

/* Display setup block view (display_mode - 0x971 = 0x5_1940, catalog 12). */
struct display_constants_record {
    char before_panel_gap[0x0e];
    int panel_gap;              /* +0x0e (0x5_194E): squares between view and panel */
    char setup_middle[0x97b];
    unsigned int step_across;   /* +0x98b (0x5_22CB): square's pixel step across */
    char colour_words[0x10];
    int text_color;             /* +0x99d (0x5_22DD) */
    char more_colour_words[0x0a];
    int char_height;            /* +0x9a9 (0x5_22E9) */
};

extern unsigned char display_mode;
extern char far shared_message_buffer[];
#define shared_panel \
    (*(struct shared_panel_record far *)QMAJIK_GAME_DATA_BASE)
#define display_constants                                      \
    (*(struct display_constants_record far *)                  \
          ((unsigned char far *)&display_mode - 2417U))
#define message_buffer shared_message_buffer
extern void draw_repeated_cell(int column, int count);
extern void moveto(int x, int y);
extern void sprintf(char far *destination, char far *format, ...);
extern void draw_game_text(int color, char far *message);

#ifndef QMAJIK_C38740_DATA_OWNER
static char royal_city_text[] = "Royal City";
static char city_sewers_text[] = "City Sewers";
static char dungeon_level_format[] = "DunLev %d";
#endif

/* Draw the panel's first line: "Royal City" on level 1, "City Sewers"
   on level 2, "DunLev %d" below; the panel column sits one gap past
   the view height, scaled by the square step across. */
int draw_dungeon_level_heading(void)
{
    draw_repeated_cell(shared_panel.view_height +
                         display_constants.panel_gap,
                     1);
    moveto((shared_panel.view_height +
                          display_constants.panel_gap) *
                             display_constants.step_across,
                         display_constants.char_height / 2 + 5);
    if (shared_panel.dungeon_level == 1) {
        draw_game_text(display_constants.text_color, royal_city_text);
    } else if (shared_panel.dungeon_level == 2) {
        draw_game_text(display_constants.text_color, city_sewers_text);
    } else {
        sprintf(message_buffer, dungeon_level_format,
                shared_panel.dungeon_level);
        draw_game_text(display_constants.text_color, message_buffer);
    }
    return 0;
}
