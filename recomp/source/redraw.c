#include "gstate.h"
/* Screen-grid redraw recovered from MAJIK.EXE. */

struct actor_position_record {
    char unused_0000[0x114];
    int display_row;
    int display_column;
    char unused_0118[0x2b];
    int actor_row;
    int actor_column;
};

extern unsigned char display_mode;
extern int far viewport_left;
extern int far viewport_top;
extern int far viewport_right;
extern int far viewport_bottom;
#define display_mode_value (*(int far *)&display_mode)
#define cell_width (*(int far *)(&display_mode + 26U))
#define cell_height (*(int far *)(&display_mode + 50U))
#define screen_image \
    (*(void far * near *)(QMAJIK_GAME_DATA_BASE + 272U))
#define output_glyph (*(unsigned char far *)(QMAJIK_GAME_DATA_BASE + 96U))
#define shared_position_state \
    (*(struct actor_position_record far *)QMAJIK_GAME_DATA_BASE)

extern void setgraphmode(int mode);
extern void settextjustify(int horizontal, int vertical);
extern void setusercharsize(int x_numerator, int x_denominator,
                            int y_numerator, int y_denominator);
extern void settextstyle(int font, int direction, int size);
extern int moveto(int x, int y);
extern void putimage(int x, int y, void far *image, int operation);
extern void draw_dungeon_level_heading(void);
extern void process_all_stages(long packed_row_and_column);
extern void redraw_map_viewport(int row, int column, int mode);
extern int draw_game_text();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define redraw_screen_cells \
    (*(int near (*)[24][20])((unsigned char near *)&nd005 + 3782))
#else
int redraw_screen_cells[24][20];
#endif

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
        process_all_stages(
            *(long far *)&shared_position_state.actor_row);
        redraw_map_viewport(shared_position_state.display_row,
                            shared_position_state.display_column, 1);
    } else {
        for (row = 0; row < rows; ++row) {
            for (column = 0; column < 24; ++column) {
                putimage((column + 1) * cell_width,
                                  (row + 1) * cell_height,
                                  screen_image, 0);
                if ((output_glyph =
                         *(unsigned char *)&redraw_screen_cells[column][row] & 0xff)
                    != ' ') {
                    moveto((column + 1) * cell_width,
                           (row + 1) * cell_height);
                    draw_game_text(redraw_screen_cells[column][row] >> 8,
                                       &output_glyph);
                }
            }
        }
    }
    return 0;
}


#undef shared_position_state
#undef output_glyph
#undef screen_image
#undef cell_height
#undef cell_width
#undef display_mode_value
