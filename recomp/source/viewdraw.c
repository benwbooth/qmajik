#include "qapi.h"
#include "maptypes.h"
#include "gstate.h"
/* Scrolling map viewport redraw recovered from MAJIK.EXE (REDRAW_VIEW, MAJIK+0x59E6). */

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define viewdraw_view_columns \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_COLUMNS_OFFSET))
#define viewdraw_view_rows \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_ROWS_OFFSET))
#define viewdraw_view_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_TOP_OFFSET))
#define viewdraw_view_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_LEFT_OFFSET))
#define viewdraw_shown_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SHOWN_TOP_OFFSET))
#define viewdraw_shown_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SHOWN_LEFT_OFFSET))
#define viewdraw_glyph_text \
    (*(unsigned char near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GLYPH_ECHO_OFFSET))
#define viewdraw_wipe_words \
    (*(qmajik_far_pointer_words near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_WIPE_IMAGE_OFFSET))
#define viewdraw_terrain \
    (*(qmajik_display_grid_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))
#else
#define viewdraw_view_columns shared_game_state.view_columns
#define viewdraw_view_rows shared_game_state.view_rows
#define viewdraw_view_top shared_game_state.view_top
#define viewdraw_view_left shared_game_state.view_left
#define viewdraw_shown_top shared_game_state.shown_top
#define viewdraw_shown_left shared_game_state.shown_left
#define viewdraw_glyph_text shared_game_state.glyph_echo.bytes[0]
#define viewdraw_wipe_words \
    QMAJIK_FAR_POINTER_WORDS(shared_game_state.view_wipe_image)
#define viewdraw_terrain \
    ((qmajik_display_grid_row far *)shared_game_state.screen_cells)
#endif
/* Square pixel steps from the presentation context (0x522CB/0x522E3). */
#define viewdraw_step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define viewdraw_step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

/* REDRAW_VIEW (MAJIK+0x59E6): draws the view whose top-left map square
   is (source_row_start, source_column_start), erasing with the wipe
   image and skipping squares whose glyph the last-drawn corner already
   shows -- unless force_redraw insists. Map rows run across the screen,
   columns down. */
int redraw_map_viewport(int source_row_start, int source_column_start,
                        int force_redraw)
{
    int end_column;
    int end_row;
    int source_column;
    int source_row;
    int glyph;
    register int row_offset;
    register int column_offset;

    end_column = source_column_start + viewdraw_view_columns;
    end_column = end_column > QMAJIK_LAST_MAP_COLUMN ?
                     QMAJIK_LAST_MAP_COLUMN : end_column;
    end_row = source_row_start + viewdraw_view_rows;
    end_row = end_row > QMAJIK_LAST_MAP_ROW ?
               QMAJIK_LAST_MAP_ROW : end_row;
    source_column = source_column_start;
    source_row = source_row_start;

    for (row_offset = 0; row_offset < viewdraw_view_rows;
         ++row_offset) {
        for (column_offset = 0;
             column_offset < viewdraw_view_columns;
             ++column_offset) {
            if (source_row > end_row || source_column > end_column) {
                putimage(
                    (row_offset + 1) * viewdraw_step_across,
                    (column_offset + 1) * viewdraw_step_down,
                    viewdraw_wipe_words.offset,
                    viewdraw_wipe_words.segment, 0);
            } else {
                glyph = viewdraw_terrain[source_row]
                            .cells[source_column].glyph;
                if (glyph != ' ') {
                    if (viewdraw_shown_top + row_offset > QMAJIK_LAST_MAP_ROW ||
                        viewdraw_shown_left + column_offset >
                            QMAJIK_LAST_MAP_COLUMN ||
                        viewdraw_terrain[viewdraw_shown_top + row_offset]
                                .cells[viewdraw_shown_left +
                                       column_offset]
                                .glyph != glyph ||
                        force_redraw != 0) {
                        putimage(
                            (row_offset + 1) * viewdraw_step_across,
                            (column_offset + 1) * viewdraw_step_down,
                            viewdraw_wipe_words.offset,
                            viewdraw_wipe_words.segment, 0);
                        moveto(
                            (row_offset + 1) * viewdraw_step_across,
                            (column_offset + 1) * viewdraw_step_down);
                        viewdraw_glyph_text = glyph;
                        draw_game_text(
                            0, &viewdraw_glyph_text);
                    }
                } else if (viewdraw_terrain[viewdraw_shown_top + row_offset]
                                   .cells[viewdraw_shown_left +
                                          column_offset]
                                   .glyph != ' ') {
                    putimage(
                        (row_offset + 1) * viewdraw_step_across,
                        (column_offset + 1) * viewdraw_step_down,
                        viewdraw_wipe_words.offset,
                        viewdraw_wipe_words.segment, 0);
                }
            }
            ++source_column;
        }
        source_column = source_column_start;
        ++source_row;
    }
    viewdraw_shown_top = viewdraw_view_top;
    viewdraw_shown_left = viewdraw_view_left;
    if (force_redraw != 0)
        draw_layered_viewport_border();
    return 0;
}
