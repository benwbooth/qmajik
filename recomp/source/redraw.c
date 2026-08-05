#include "qapi.h"
#include "gstate.h"
/* Screen-grid redraw recovered from MAJIK.EXE. */

extern unsigned char video_class;
extern int far viewport_left;
extern int far viewport_top;
extern int far viewport_right;
extern int far viewport_bottom;
#define display_mode_value (*(int far *)&video_class)
/* Pixel steps of one square, from the display block (0x5_22cb/0x5_22e3). */
#define step_across (*(int far *)(&video_class + 26U))
#define step_down (*(int far *)(&video_class + 50U))
/* The wipe image at DGROUP+0x110 (0x4_0680) that blanks one square. */
#define screen_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))
/* DGROUP+0x60: the one-character string a glyph is drawn through. */
#define output_glyph (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + 96U))

#ifndef __clang__
extern void setgraphmode(int mode);
#endif
#ifndef __clang__
extern void settextjustify(int horizontal, int vertical);
#endif
#ifndef __clang__
extern void setusercharsize(int x_numerator, int x_denominator,
                            int y_numerator, int y_denominator);
#endif
#ifndef __clang__
extern void settextstyle(int font, int direction, int size);
#endif
#ifndef __clang__
extern int moveto(int x, int y);
#endif
#ifndef __clang__
extern void putimage(int x, int y, void far *image, int operation);
#endif
#ifndef __clang__
extern void draw_dungeon_level_heading(void);
#endif
#ifndef __clang__
extern void refresh_creature_panel(long packed_row_and_column);
#endif
#ifndef __clang__
extern void redraw_map_viewport(int row, int column, int mode);
#endif
#ifndef __clang__
extern int draw_game_text();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define redraw_screen_cells \
    (*(int near (*)[QMAJIK_SCREEN_CELL_COLUMNS][QMAJIK_SCREEN_CELL_ROWS])((unsigned char near *)&menu_display_data + 3782))
#else
int redraw_screen_cells[QMAJIK_SCREEN_CELL_COLUMNS][QMAJIK_SCREEN_CELL_ROWS];
#endif

/* Restore the map squares a menu page covered. Video class 2 rebuilds
   the whole view instead (handing refresh_creature_panel the hero pointer
   packed as a long); otherwise each saved cell -- glyph in the low
   byte, colour in the high -- is wiped and redrawn from the copy that
   viewport.c parked at menu_display_data+3782. Map rows run across the screen, so
   the outer loop steps screen rows and the inner one the 24 columns. */
int redraw_screen_rows(int rows)
{
    register int row;
    register int column;

    if (display_mode_value == 2) {
        setgraphmode(0);
        settextjustify(0, 2);
        setusercharsize(1, 1, 1, 1);
        settextstyle(0, 0, 0);
        setusercharsize(viewport_left, viewport_right,
                        viewport_top, viewport_bottom);
        settextstyle(0, 0, 0);
        draw_dungeon_level_heading();
        refresh_creature_panel(
            *(long far *)&shared_game_state.hero);
        redraw_map_viewport(shared_game_state.view_top,
                            shared_game_state.view_left, 1);
    } else {
        for (row = 0; row < rows; ++row) {
            for (column = 0; column < QMAJIK_SCREEN_CELL_COLUMNS; ++column) {
                putimage((column + 1) * step_across,
                                  (row + 1) * step_down,
                                  screen_image, 0);
                if ((output_glyph =
                         *(unsigned char *)&redraw_screen_cells[column][row] & QMAJIK_LOW_BYTE_MASK)
                    != ' ') {
                    moveto((column + 1) * step_across,
                           (row + 1) * step_down);
                    draw_game_text(redraw_screen_cells[column][row] >> 8,
                                       &output_glyph);
                }
            }
        }
    }
    return 0;
}


#undef output_glyph
#undef screen_image
#undef step_down
#undef step_across
#undef display_mode_value
