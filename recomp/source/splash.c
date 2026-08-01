/* Splash-screen artwork dispatcher recovered from MAJIK.EXE. */

int splash_graphics_ready;
int splash_display_type;

extern char far *current_splash_driver(void);
extern int splash_compare(char far *left, char far *right);
extern int splash_adapter(void);
extern void prepare_splash_art(void);
extern void draw_splash_art(char far *name, int x, int y,
                            int color, int operation);
extern void splash_pause(int ticks);

char splash_hercules[] = "HERC";
char splash_dragon_left[] = "drag1";
char splash_dragon_right[] = "drag2";
char splash_logo[] = "majlogo";
char splash_cga_logo[] = "mlogocga";
char splash_cga_dragon[] = "drag1cga";
char splash_illustration_four[] = "ill4";
char splash_cga_illustration_four[] = "ill4cga";
char splash_death[] = "deth";
char splash_cga_death[] = "dethcga";
char splash_background[] = "mbackc";
char splash_cga_background[] = "mbackcga";
char splash_illustration_zero[] = "ill0";
char splash_cga_illustration_zero[] = "ill0cga";

int show_splash_art(int picture)
{
    register int adapter;

    if (splash_graphics_ready == 0)
        return 0;
    switch (picture) {
    case 0:
        if (splash_display_type == 1) {
            if (splash_compare(current_splash_driver(),
                               splash_hercules) == 0) {
                draw_splash_art(splash_dragon_left, 150, 10, 1, 0);
                draw_splash_art(splash_dragon_right, 389, 0, 1, 0);
                splash_pause(7);
                draw_splash_art(splash_logo, 140, 242, 1, 0);
            } else {
                if ((adapter = splash_adapter()) == 1 || adapter == 1 ||
                    adapter == 0 ||
                    adapter == 1) {
                    draw_splash_art(splash_dragon_left, 130, 30, 4, 0);
                    draw_splash_art(splash_dragon_right, 369, 20, 4, 0);
                    splash_pause(7);
                    draw_splash_art(splash_cga_logo, 170, 270, 15, 0);
                } else {
                    prepare_splash_art();
                    draw_splash_art(splash_dragon_left, 130, 30, 4, 0);
                    draw_splash_art(splash_dragon_right, 369, 20, 4, 0);
                    splash_pause(7);
                    draw_splash_art(splash_logo, 120, 300, 15, 0);
                }
            }
        } else if (splash_display_type == 2) {
            draw_splash_art(splash_cga_dragon, 35, 0, 2, 0);
            splash_pause(7);
            draw_splash_art(splash_cga_logo, 30, 134, 3, 0);
        } else {
            prepare_splash_art();
            draw_splash_art(splash_cga_dragon, 50, 25, 1, 0);
            splash_pause(7);
            draw_splash_art(splash_cga_logo, 325, 50, 1, 0);
        }
        break;
    case 1:
        if (splash_display_type == 1)
            draw_splash_art(splash_illustration_four, 215, 38, 15, 0);
        else
            draw_splash_art(splash_cga_illustration_four, 221, 25, 15, 0);
        break;
    case 2:
        if (splash_display_type == 1)
            draw_splash_art(splash_death, 215, 23, 15, 0);
        else
            draw_splash_art(splash_cga_death, 220, 10, 15, 0);
        break;
    case 3:
        if (splash_display_type == 1)
            draw_splash_art(splash_background, 215, 20, 15, 0);
        else
            draw_splash_art(splash_cga_background, 220, 10, 15, 0);
        break;
    case 4:
        if (splash_display_type == 1)
            draw_splash_art(splash_illustration_zero, 215, 20, 15, 0);
        else
            draw_splash_art(splash_cga_illustration_zero, 220, 4, 15, 0);
        break;
    }
    return 0;
}
