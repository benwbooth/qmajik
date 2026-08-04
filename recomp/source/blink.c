#include "gstate.h"
/* Three-cycle map-cell blink recovered from MAJIK.EXE. */

struct blink_actor;

struct blink_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct blink_row {
    struct blink_cell cells[50];
};

struct blink_shared_state {
    char unused_0000[0x60];
    unsigned char display_character;
    char unused_0061[0xaf];
    long screen_extent;
    int viewport_row;
    int viewport_column;
    char unused_0118[0x23];
    struct blink_row far *map;
    char unused_013f[4];
    struct blink_actor far *current_actor;
};

#define shared_blink_state \
    (*(struct blink_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char display_mode;
#define blink_cell_width \
    (*(unsigned int far *)(&display_mode + 26U))
#define blink_draw_mode \
    (*(int far *)(&display_mode + 40U))
#define blink_cell_height \
    (*(unsigned int far *)(&display_mode + 50U))
extern int path_reaches_coordinate();
extern int position_is_in_view(int row, int column);
extern void putimage();
extern void moveto(int x, int y);
extern void draw_game_text(int mode, char far *character);

int blink_map_position(unsigned char character, register int row,
                       register int column)
{
    int cycle;
    int delay;

    if (path_reaches_coordinate(shared_blink_state.current_actor,
                                  row, column) != 0 &&
        position_is_in_view(row, column) == 1) {
        for (cycle = 0; cycle < 3; ++cycle) {
            putimage(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_cell_height,
                shared_blink_state.screen_extent, 0);
            moveto(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_cell_height);
            shared_blink_state.display_character = character;
            draw_game_text(blink_draw_mode,
                                 &shared_blink_state.display_character);
            for (delay = 1; delay <= 16000; ++delay) {
            }

            putimage(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_cell_height,
                shared_blink_state.screen_extent, 0);
            moveto(
                (row - shared_blink_state.viewport_row + 1) *
                    blink_cell_width,
                (column - shared_blink_state.viewport_column + 1) *
                    blink_cell_height);
            if ((shared_blink_state.display_character =
                     shared_blink_state.map[row].cells[column].glyph) != ' ')
                draw_game_text(0,
                                     &shared_blink_state.display_character);
            for (delay = 1; delay <= 16000; ++delay) {
            }
        }
    }
    return 0;
}
