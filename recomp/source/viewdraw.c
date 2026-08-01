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
    int clear_width;
    int clear_height;
    int current_view_row;
    int current_view_column;
    char unused_0018[0x48];
    unsigned char output_glyph;
    char unused_0061[0xc8];
    int previous_view_row;
    int previous_view_column;
    char unused_012d[0x0e];
    struct viewdraw_row far *display;
};

struct viewdraw_state viewdraw_state;

extern unsigned int viewdraw_row_scale;
extern unsigned int viewdraw_column_scale;
extern void clear_viewdraw_cell(int row_pixels, int column_pixels,
                                int width, int height, int color);
extern void move_viewdraw_cursor(int row_pixels, int column_pixels);
extern void draw_viewdraw_glyph(int mode, unsigned char far *glyph);
extern void finish_viewdraw(void);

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
                clear_viewdraw_cell(
                    (row_offset + 1) * viewdraw_row_scale,
                    (column_offset + 1) * viewdraw_column_scale,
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
                        clear_viewdraw_cell(
                            (row_offset + 1) * viewdraw_row_scale,
                            (column_offset + 1) * viewdraw_column_scale,
                            viewdraw_state.clear_width,
                            viewdraw_state.clear_height, 0);
                        move_viewdraw_cursor(
                            (row_offset + 1) * viewdraw_row_scale,
                            (column_offset + 1) * viewdraw_column_scale);
                        viewdraw_state.output_glyph = glyph;
                        draw_viewdraw_glyph(
                            0, &viewdraw_state.output_glyph);
                    }
                } else if (viewdraw_state
                                   .display[viewdraw_state.previous_view_row +
                                            row_offset]
                                   .cells[viewdraw_state.previous_view_column +
                                          column_offset]
                                   .glyph != ' ') {
                    clear_viewdraw_cell(
                        (row_offset + 1) * viewdraw_row_scale,
                        (column_offset + 1) * viewdraw_column_scale,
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
        finish_viewdraw();
    return 0;
}
