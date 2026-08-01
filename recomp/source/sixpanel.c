/* Six-line panel drawing sequence recovered from MAJIK.EXE. */

extern int panel_origin_x;
extern int panel_line_height;
extern int panel_text_color;

extern void begin_panel_draw(void);
extern void reset_graphics_state(void);
extern void prepare_panel_text(void);
extern void position_graphics_cursor(int x, int y);
extern void draw_panel_text(int color, char far *text);
extern int read_panel_key(void);
extern void finish_panel_text(void);
extern void finish_panel_draw(void);
extern void select_panel_mode(int mode);

char panel_line_one[] = "line one";
char panel_line_two[] = "line two";
char panel_line_three[] = "line three";
char panel_line_four[] = "line four";
char panel_line_five[] = "line five";
char panel_line_six[] = "line six";

void draw_six_line_panel(void)
{
    begin_panel_draw();
    reset_graphics_state();
    prepare_panel_text();

    position_graphics_cursor(panel_origin_x, panel_line_height);
    draw_panel_text(panel_text_color, panel_line_one);
    position_graphics_cursor(panel_origin_x, panel_line_height * 3);
    draw_panel_text(panel_text_color, panel_line_two);
    position_graphics_cursor(panel_origin_x, panel_line_height << 2);
    draw_panel_text(panel_text_color, panel_line_three);
    position_graphics_cursor(panel_origin_x, panel_line_height * 6);
    draw_panel_text(panel_text_color, panel_line_four);
    position_graphics_cursor(panel_origin_x, panel_line_height * 7);
    draw_panel_text(panel_text_color, panel_line_five);
    position_graphics_cursor(panel_origin_x, panel_line_height * 9);
    draw_panel_text(panel_text_color, panel_line_six);

    read_panel_key();
    reset_graphics_state();
    finish_panel_text();
    finish_panel_draw();
    select_panel_mode(1);
}
