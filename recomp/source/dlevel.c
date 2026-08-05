#include "qapi.h"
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

#ifndef QMAJIK_STATUS_VIEW_DATA_OWNER
static char royal_city_text[] = "Royal City";
static char city_sewers_text[] = "City Sewers";
static char dungeon_level_format[] = "DunLev %d";
#endif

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
        sprintf(message_buffer, dungeon_level_format,
                shared_panel.dungeon_level);
        draw_game_text(display_constants.text_colour, message_buffer);
    }
    return 0;
}
