/* Keyboard-command help screen recovered from MAJIK.EXE. */

#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#include "majik.h"
#endif

#define help_title_y \
    (*(int far *)((unsigned char far *)&display_mode + 50U))
#define help_column_scale \
    (*(int far *)((unsigned char far *)&display_mode + 34U))
#define help_text_color \
    (*(int far *)((unsigned char far *)&display_mode + 44U))
#define help_line_height \
    (*(int far *)((unsigned char far *)&display_mode + 56U))

#ifdef QMAJIK_NATIVE_DATA_C041
#define help_current_view_x (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define help_current_view_y (*(int near *)QMAJIK_ND000_ADDRESS(278))
#define help_screen_context (*(void far * near *)QMAJIK_ND000_ADDRESS(323))
#define help_title ((char near *)QMAJIK_ND000_ADDRESS(978))
#define help_entries (*(char far * near (*)[36])QMAJIK_ND000_ADDRESS(110))
#else
int help_current_view_x;
int help_current_view_y;
void far *help_screen_context;
char help_title[] = "MAJIK Command Summary";
char far *help_entries[36];
#endif

extern int initialize_alternate_text_layout(void);
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
extern void cleardevice(void);
#endif
#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#endif
extern int read_and_echo_key(void);
extern int initialize_graphics_text_layout(void);
extern int draw_dungeon_level_heading(void);

int help_screen(unused)
int unused;
{
    register int index;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    moveto(help_column_scale * 20, help_title_y);
    draw_game_text(help_text_color, help_title);
    for (index = 0; index < 36; index += 2) {
        moveto(help_column_scale * 6,
               help_line_height * index / 2 +
                   (help_line_height / 2 + 5) * 2);
        draw_game_text(help_text_color, help_entries[index]);
        moveto(help_column_scale * 32,
               help_line_height * index / 2 +
                   (help_line_height / 2 + 5) * 2);
        draw_game_text(help_text_color, help_entries[index + 1]);
    }
    moveto(help_column_scale * 20,
           (help_line_height / 2 + 5) * 21);
    read_and_echo_key();
    initialize_graphics_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    redraw_map_viewport(help_current_view_x, help_current_view_y, 1);
    process_all_stages(help_screen_context);
    draw_dungeon_level_heading();
    return 0;
}
