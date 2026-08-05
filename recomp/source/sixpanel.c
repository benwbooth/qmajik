/* Six-line game-over/exit panel recovered from MAJIK.EXE. */

extern unsigned char video_class;
/* Display setup words (base 0x5_1940): message x, char height, text colour. */
#define panel_message_x (*(int far *)(&video_class + 34U))
#define panel_char_height (*(int far *)(&video_class + 56U))
#define panel_text_color (*(int far *)(&video_class + 44U))

extern int initialize_alternate_text_layout(void);
extern void cleardevice(void);
extern void draw_layered_viewport_border(void);
extern void moveto(int x, int y);
extern void draw_game_text(int color, char far *text);
extern int read_key_code(void);
extern void closegraph(void);
extern void restorecrtmode(void);
extern void exit(int mode);

#ifndef QMAJIK_STATUS_VIEW_DATA_OWNER
char panel_line_one[] = "QUICK MAJIK IS OVER";
char panel_line_two[] = "thanks for playing QUICK MAJIK";
char panel_line_three[] = "by NEUROSPORT";
char panel_line_four[] = "see readme.doc for details on how to";
char panel_line_five[] = "order the advanced player version";
char panel_line_six[] = "line six";
#endif

/* Draw the six farewell lines, wait for a key, shut the graphics mode
   down and leave the program with exit code 1. */
void draw_six_line_panel(void)
{
    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();

    moveto(panel_message_x, panel_char_height);
    draw_game_text(panel_text_color, panel_line_one);
    moveto(panel_message_x, panel_char_height * 3);
    draw_game_text(panel_text_color, panel_line_two);
    moveto(panel_message_x, panel_char_height << 2);
    draw_game_text(panel_text_color, panel_line_three);
    moveto(panel_message_x, panel_char_height * 6);
    draw_game_text(panel_text_color, panel_line_four);
    moveto(panel_message_x, panel_char_height * 7);
    draw_game_text(panel_text_color, panel_line_five);
    moveto(panel_message_x, panel_char_height * 9);
    draw_game_text(panel_text_color, panel_line_six);

    read_key_code();
    cleardevice();
    closegraph();
    restorecrtmode();
    exit(1);
}
