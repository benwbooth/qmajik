/* Title/information screen recovered from MAJIK.EXE. */

int title_origin_x;
int title_text_color;
int title_line_height;

extern void clear_graphics_screen(void);
extern void draw_title_art(void);
extern void position_graphics_cursor(int x, int y);
extern void draw_title_text(int color, char far *text);
extern int title_key_ready(int mode);
extern void service_title_wait(int event);
extern void finish_title_screen(void);

static char video_mode_line[] = "VGA STD 640x480";
static char alternate_mode_line[] = "CGA AND EGA HI ONLY";
static char copyright_line[] = "  MAJIK (c) copyright 1990/1991";
static char rights_line[] = "  all rights reserved";
static char company_line[] = "  NEUROSPORT (tm)";
static char address_line[] = "  4206 Scott Dr.";
static char city_line[] = "  Rowlett, TX";
static char continue_line[] = "HIT ANY KEY TO CONTINUE";

int show_title_information(void)
{
    clear_graphics_screen();
    draw_title_art();

    position_graphics_cursor(title_origin_x, title_line_height * 6);
    draw_title_text(title_text_color, video_mode_line);
    position_graphics_cursor(title_origin_x, title_line_height * 7);
    draw_title_text(title_text_color, alternate_mode_line);
    position_graphics_cursor(title_origin_x, title_line_height * 9);
    draw_title_text(title_text_color, copyright_line);
    position_graphics_cursor(title_origin_x, title_line_height * 10);
    draw_title_text(title_text_color, rights_line);
    position_graphics_cursor(title_origin_x, title_line_height * 11);
    draw_title_text(title_text_color, company_line);
    position_graphics_cursor(title_origin_x, title_line_height * 12);
    draw_title_text(title_text_color, address_line);
    position_graphics_cursor(title_origin_x, title_line_height * 13);
    draw_title_text(title_text_color, city_line);
    position_graphics_cursor(title_origin_x, title_line_height * 15);
    draw_title_text(title_text_color, continue_line);

    while (title_key_ready(1) == 0)
        service_title_wait(18);
    finish_title_screen();
    return 0;
}
