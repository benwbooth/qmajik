/* Scrolling map viewport redraw recovered from MAJIK.EXE. */

struct viewdraw_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct viewdraw_row {
    struct viewdraw_cell cells[50];
};

struct viewdraw_state {
    char unused_0000[0x0c];
    int view_columns;
    int view_rows;
    char unused_0010[8];
    char unused_0018[0x48];
    unsigned char output_glyph;
    char unused_0061[0xaf];
    int clear_width;
    int clear_height;
    int current_view_row;
    int current_view_column;
    char unused_0118[0x11];
    int previous_view_row;
    int previous_view_column;
    char unused_012d[0x0e];
    struct viewdraw_row far *display;
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define viewdraw_state (*(struct viewdraw_state near *)QMAJIK_ND000_ADDRESS(0))
#else
struct viewdraw_state viewdraw_state;
#endif
#define viewdraw_cell_width \
    (*(int far *)((unsigned char far *)&display_mode + 26U))
#define viewdraw_cell_height \
    (*(int far *)((unsigned char far *)&display_mode + 50U))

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

    end_column = source_column_start + viewdraw_state.view_columns;
    end_column = end_column > 49 ? 49 : end_column;
    end_row = source_row_start + viewdraw_state.view_rows;
    end_row = end_row > 99 ? 99 : end_row;
    source_column = source_column_start;
    source_row = source_row_start;

    for (row_offset = 0; row_offset < viewdraw_state.view_rows;
         ++row_offset) {
        for (column_offset = 0;
             column_offset < viewdraw_state.view_columns;
             ++column_offset) {
            if (source_row > end_row || source_column > end_column) {
                putimage(
                    (row_offset + 1) * viewdraw_cell_width,
                    (column_offset + 1) * viewdraw_cell_height,
                    viewdraw_state.clear_width,
                    viewdraw_state.clear_height, 0);
            } else {
                glyph = viewdraw_state.display[source_row]
                            .cells[source_column].glyph;
                if (glyph != ' ') {
                    if (viewdraw_state.previous_view_row + row_offset > 99 ||
                        viewdraw_state.previous_view_column + column_offset >
                            49 ||
                        viewdraw_state
                                .display[viewdraw_state.previous_view_row +
                                         row_offset]
                                .cells[viewdraw_state.previous_view_column +
                                       column_offset]
                                .glyph != glyph ||
                        force_redraw != 0) {
                        putimage(
                            (row_offset + 1) * viewdraw_cell_width,
                            (column_offset + 1) * viewdraw_cell_height,
                            viewdraw_state.clear_width,
                            viewdraw_state.clear_height, 0);
                        moveto(
                            (row_offset + 1) * viewdraw_cell_width,
                            (column_offset + 1) * viewdraw_cell_height);
                        viewdraw_state.output_glyph = glyph;
                        draw_game_text(
                            0, &viewdraw_state.output_glyph);
                    }
                } else if (viewdraw_state
                                   .display[viewdraw_state.previous_view_row +
                                            row_offset]
                                   .cells[viewdraw_state.previous_view_column +
                                          column_offset]
                                   .glyph != ' ') {
                    putimage(
                        (row_offset + 1) * viewdraw_cell_width,
                        (column_offset + 1) * viewdraw_cell_height,
                        viewdraw_state.clear_width,
                        viewdraw_state.clear_height, 0);
                }
            }
            ++source_column;
        }
        source_column = source_column_start;
        ++source_row;
    }
    viewdraw_state.previous_view_row = viewdraw_state.current_view_row;
    viewdraw_state.previous_view_column =
        viewdraw_state.current_view_column;
    if (force_redraw != 0)
        draw_layered_viewport_border();
    return 0;
}
