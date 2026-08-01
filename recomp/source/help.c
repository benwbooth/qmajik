/* Keyboard-command help screen recovered from MAJIK.EXE. */

#include "majik.h"

extern int cell_width;
extern int cell_height;
extern int text_colour;
extern int help_title_y;
int help_current_view_x;
int help_current_view_y;
void far *help_screen_context;
char help_title[1];
char far *help_entries[36];

extern int initialize_alternate_text_layout(void);
extern void cleardevice(void);
extern int draw_layered_viewport_border(void);
extern void moveto(int x, int y);
extern int draw_game_text(int colour, char far *text);
extern int read_and_route_key(void);
extern int initialize_graphics_text_layout(void);
extern int redraw_map_viewport(int row, int column, int force);
extern int process_all_stages(void far *context);
extern int draw_dungeon_level_heading(void);

int help_screen(int unused)
{
    register int index;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    moveto(cell_width * 20, help_title_y);
    draw_game_text(text_colour, help_title);
    for (index = 0; index < 36; index += 2) {
        moveto(cell_width * 6,
               cell_height * index / 2 + (cell_height / 2 + 5) * 2);
        draw_game_text(text_colour, help_entries[index]);
        moveto(cell_width * 32,
               cell_height * index / 2 + (cell_height / 2 + 5) * 2);
        draw_game_text(text_colour, help_entries[index + 1]);
    }
    moveto(cell_width * 20, (cell_height / 2 + 5) * 21);
    read_and_route_key();
    initialize_graphics_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    redraw_map_viewport(help_current_view_x, help_current_view_y, 1);
    process_all_stages(help_screen_context);
    draw_dungeon_level_heading();
    return 0;
}
