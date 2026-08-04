/* Splash-screen artwork dispatcher recovered from MAJIK.EXE. */

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near option_pictures_enabled;
extern int near display_mode;
#define splash_graphics_ready option_pictures_enabled
#define splash_display_type display_mode
#else
int splash_graphics_ready;
int splash_display_type;
#endif

extern char far *getdrivername(void);
extern int text_different(char far *left, char far *right);
extern int getgraphmode(void);
extern int draw_layered_viewport_border(void);
/* This historical call shape is the ABI-compatible picture-loader entry. */
extern int load_reaction_resource();
extern int play_sound_effect(int effect);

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

/*
 * Draw one of the five full-screen pictures when pictures are on:
 * 0 the title (the two dragon halves, sound effect 7, and the logo),
 * 1 illustration "ill4", 2 the death picture "deth", 3 the background
 * "mbackc", 4 illustration "ill0".  Each case picks the resource
 * variant and placement for the current video class; the Hercules
 * driver gets its own title placement.
 */
int show_splash_art(int picture)
{
    register int adapter;

    if (splash_graphics_ready == 0)
        return 0;
    switch (picture) {
    case 0:
        if (splash_display_type == 1) {
            if (text_different(getdrivername(), splash_hercules) == 0) {
                load_reaction_resource(splash_dragon_left, 150, 10, 1, 0);
                load_reaction_resource(splash_dragon_right, 389, 0, 1, 0);
                play_sound_effect(7);
                load_reaction_resource(splash_logo, 140, 242, 1, 0);
            } else {
                if ((adapter = getgraphmode()) == 1 || adapter == 1 ||
                    adapter == 0 ||
                    adapter == 1) {
                    load_reaction_resource(splash_dragon_left, 130, 30, 4, 0);
                    load_reaction_resource(splash_dragon_right, 369, 20, 4, 0);
                    play_sound_effect(7);
                    load_reaction_resource(splash_cga_logo, 170, 270, 15, 0);
                } else {
                    draw_layered_viewport_border();
                    load_reaction_resource(splash_dragon_left, 130, 30, 4, 0);
                    load_reaction_resource(splash_dragon_right, 369, 20, 4, 0);
                    play_sound_effect(7);
                    load_reaction_resource(splash_logo, 120, 300, 15, 0);
                }
            }
        } else if (splash_display_type == 2) {
            load_reaction_resource(splash_cga_dragon, 35, 0, 2, 0);
            play_sound_effect(7);
            load_reaction_resource(splash_cga_logo, 30, 134, 3, 0);
        } else {
            draw_layered_viewport_border();
            load_reaction_resource(splash_cga_dragon, 50, 25, 1, 0);
            play_sound_effect(7);
            load_reaction_resource(splash_cga_logo, 325, 50, 1, 0);
        }
        break;
    case 1:
        if (splash_display_type == 1)
            load_reaction_resource(splash_illustration_four, 215, 38, 15, 0);
        else
            load_reaction_resource(splash_cga_illustration_four, 221, 25, 15, 0);
        break;
    case 2:
        if (splash_display_type == 1)
            load_reaction_resource(splash_death, 215, 23, 15, 0);
        else
            load_reaction_resource(splash_cga_death, 220, 10, 15, 0);
        break;
    case 3:
        if (splash_display_type == 1)
            load_reaction_resource(splash_background, 215, 20, 15, 0);
        else
            load_reaction_resource(splash_cga_background, 220, 10, 15, 0);
        break;
    case 4:
        if (splash_display_type == 1)
            load_reaction_resource(splash_illustration_zero, 215, 20, 15, 0);
        else
            load_reaction_resource(splash_cga_illustration_zero, 220, 4, 15, 0);
        break;
    }
    return 0;
}
