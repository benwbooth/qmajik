/* Screen-grid redraw recovered from MAJIK.EXE. */

struct actor_position_record {
    char unused_0000[0x114];
    int display_row;
    int display_column;
    char unused_0118[0x2b];
    int actor_row;
    int actor_column;
};

extern int far display_mode;
extern int far cell_width;
extern int far cell_height;
extern int far text_scale_x_numerator;
extern int far text_scale_x_denominator;
extern int far text_scale_y_numerator;
extern int far text_scale_y_denominator;
extern int far viewport_left;
extern int far viewport_top;
extern int far viewport_right;
extern int far viewport_bottom;
extern void far * far screen_image;
extern unsigned char far output_glyph;
extern struct actor_position_record far shared_position_state;

extern void setgraphmode(int mode);
extern void settextjustify(int horizontal, int vertical);
extern void setusercharsize(int x_numerator, int x_denominator,
                            int y_numerator, int y_denominator);
extern void settextstyle(int font, int direction, int size);
extern void moveto(int x, int y);
extern void draw_screen_image(int x, int y, void far *image, int operation);
extern void prepare_screen_redraw(void);
extern void draw_actor_map_position(long packed_row_and_column);
extern void refresh_map_display(int row, int column, int mode);
extern void draw_display_glyph(int color, unsigned char far *glyph);

int redraw_screen_cells[24][20];

int redraw_screen_rows(int rows)
{
    register int row;
    register int column;

    if (display_mode == 2) {
        setgraphmode(0);
        settextjustify(0, 2);
        setusercharsize(1, 1, 1, 1);
        settextstyle(0, 0, 0);
        setusercharsize(text_scale_x_numerator, text_scale_x_denominator,
                        text_scale_y_numerator, text_scale_y_denominator);
        settextstyle(0, 0, 0);
        prepare_screen_redraw();
        draw_actor_map_position(
            *(long far *)&shared_position_state.actor_row);
        refresh_map_display(shared_position_state.display_row,
                            shared_position_state.display_column, 1);
    } else {
        for (row = 0; row < rows; ++row) {
            for (column = 0; column < 24; ++column) {
                draw_screen_image((column + 1) * cell_width,
                                  (row + 1) * cell_height,
                                  screen_image, 0);
                if ((output_glyph =
                         *(unsigned char *)&redraw_screen_cells[column][row] & 0xff)
                    != ' ') {
                    moveto((column + 1) * cell_width,
                           (row + 1) * cell_height);
                    draw_display_glyph(redraw_screen_cells[column][row] >> 8,
                                       &output_glyph);
                }
            }
        }
    }
    return 0;
}
