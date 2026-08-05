#include "qapi.h"
#include "gstate.h"
/* Three-cycle map-cell blink recovered from MAJIK.EXE. */

extern unsigned char video_class;
/* Display-constants words around the public video_class: square pixel
   width at +26, text draw mode at +40, square pixel height at +50 (the
   same offsets redraw.c and relocate.c use). */
#define blink_cell_width \
    (*(unsigned int far *)(&video_class + 26U))
#define blink_draw_mode \
    (*(int far *)(&video_class + 40U))
#define blink_cell_height \
    (*(unsigned int far *)(&video_class + 50U))
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int position_is_in_view(int row, int column);
#endif
#ifndef __clang__
extern void putimage();
#endif
#ifndef __clang__
extern void moveto(int x, int y);
#endif
#ifndef __clang__
extern void draw_game_text(int mode, char far *character);
#endif

/* Flash `character` over the map square three times when the hero can see
   it and it is inside the view, repainting the saved square image and the
   real glyph between flashes; the empty 16000-count loops pace the blink. */
int blink_map_position(unsigned char character, register int row,
                       register int column)
{
    int cycle;
    int delay;

    if (can_see_coordinate(shared_game_state.hero,
                                  row, column) != 0 &&
        position_is_in_view(row, column) == 1) {
        for (cycle = 0; cycle < 3; ++cycle) {
            putimage(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height,
                shared_game_state.view_wipe_image, 0);
            moveto(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height);
            shared_game_state.glyph_echo.bytes[0] = character;
            draw_game_text(blink_draw_mode,
                                 shared_game_state.glyph_echo.bytes);
            for (delay = 1; delay <= 16000; ++delay) {
            }

            putimage(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height,
                shared_game_state.view_wipe_image, 0);
            moveto(
                (row - shared_game_state.view_top + 1) *
                    blink_cell_width,
                (column - shared_game_state.view_left + 1) *
                    blink_cell_height);
            if ((shared_game_state.glyph_echo.bytes[0] =
                     shared_game_state.screen_cells[row][column].glyph) != ' ')
                draw_game_text(0,
                                     shared_game_state.glyph_echo.bytes);
            for (delay = 1; delay <= 16000; ++delay) {
            }
        }
    }
    return 0;
}
