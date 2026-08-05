#include "gstate.h"
/* Screen-grid redraw recovered from MAJIK.EXE. */

/* View of the game-state block at DGROUP+0: the view corner at +0x114
   and the hero pointer's two words at +0x143 (0x4_06B3). */
struct actor_position_record {
    unsigned char state_before_view[0x114];
    int view_top;               /* +0x114 (0x4_0684): top map row on screen */
    int view_left;              /* +0x116 (0x4_0686): left map column on screen */
    unsigned char state_before_hero[0x2b];      /* clock, dungeon level, shown corner,
                                                   event queue, message line (catalog 11) */
    int hero_offset;            /* +0x143: low word of the hero pointer */
    int hero_segment;           /* +0x145: high word of the hero pointer */
};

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
extern void refresh_creature_panel(long packed_row_and_column);
extern void redraw_map_viewport(int row, int column, int mode);
extern int draw_game_text();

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
            *(long far *)&shared_position_state.hero_offset);
        redraw_map_viewport(shared_position_state.view_top,
                            shared_position_state.view_left, 1);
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


#undef shared_position_state
#undef output_glyph
#undef screen_image
#undef step_down
#undef step_across
#undef display_mode_value
