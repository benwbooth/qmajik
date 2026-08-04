#include "gstate.h"
/* Dungeon-level heading renderer recovered from MAJIK.EXE. */

struct shared_panel_record {
    char unused_0000[0x0e];
    int panel_column;
    char unused_0010[0x110];
    int dungeon_level;
};

struct display_constants_record {
    char unused_0000[0x0e];
    int panel_column;
    char unused_0010[0x97b];
    unsigned int cell_width;
    char unused_098d[0x10];
    int text_color;
    char unused_099f[0x0a];
    int cell_height;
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

int draw_dungeon_level_heading(void)
{
    draw_repeated_cell(shared_panel.panel_column +
                         display_constants.panel_column,
                     1);
    moveto((shared_panel.panel_column +
                          display_constants.panel_column) *
                             display_constants.cell_width,
                         display_constants.cell_height / 2 + 5);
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
