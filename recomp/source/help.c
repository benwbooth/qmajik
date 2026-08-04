/* Keyboard-command help screen recovered from MAJIK.EXE (MAJIK+0x5C40). */

#ifndef QMAJIK_VIEW_TRANSLATION_UNIT
#include "majik.h"
#endif

/* Presentation-context metrics (recomp/NAMING-catalog.md section 12). */
#define help_step_down \
    (*(int far *)((unsigned char far *)&display_mode + 50U))  /* 0x522E3 */
#define help_char_width \
    (*(int far *)((unsigned char far *)&display_mode + 34U))  /* 0x522D5 */
#define help_text_color \
    (*(int far *)((unsigned char far *)&display_mode + 44U))  /* 0x522DD */
#define help_char_height \
    (*(int far *)((unsigned char far *)&display_mode + 56U))  /* 0x522E9 */

#ifdef QMAJIK_NATIVE_DATA_C041
#define help_view_top (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define help_view_left (*(int near *)QMAJIK_ND000_ADDRESS(278))
#define help_hero (*(void far * near *)QMAJIK_ND000_ADDRESS(323))
#define help_title ((char near *)QMAJIK_ND000_ADDRESS(978))
#define help_entries (*(char far * near (*)[36])QMAJIK_ND000_ADDRESS(110))
#else
int help_view_top;               /* 0x40684: first map row the view shows */
int help_view_left;              /* 0x40686: first map column shown */
void far *help_hero;             /* 0x406B3: the hero */
char help_title[] = "MAJIK Command Summary";
char far *help_entries[36];      /* 0x405DE: the command strings */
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

/* Draws the two-column command summary over the play field, waits for a
   key, then rebuilds the map view and the panel. */
int help_screen(unused)
int unused;
{
    register int index;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    moveto(help_char_width * 20, help_step_down);
    draw_game_text(help_text_color, help_title);
    for (index = 0; index < 36; index += 2) {
        moveto(help_char_width * 6,
               help_char_height * index / 2 +
                   (help_char_height / 2 + 5) * 2);
        draw_game_text(help_text_color, help_entries[index]);
        moveto(help_char_width * 32,
               help_char_height * index / 2 +
                   (help_char_height / 2 + 5) * 2);
        draw_game_text(help_text_color, help_entries[index + 1]);
    }
    moveto(help_char_width * 20,
           (help_char_height / 2 + 5) * 21);
    read_and_echo_key();
    initialize_graphics_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    redraw_map_viewport(help_view_top, help_view_left, 1);
    process_all_stages(help_hero);
    draw_dungeon_level_heading();
    return 0;
}
