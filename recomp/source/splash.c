#include "qapi.h"
#include "qconst.h"
/* Splash-screen artwork dispatcher recovered from MAJIK.EXE. */

enum splash_picture {
    SPLASH_TITLE_PICTURE = 0,
    SPLASH_ILLUSTRATION_FOUR_PICTURE = 1,
    SPLASH_DEATH_PICTURE = 2,
    SPLASH_BACKGROUND_PICTURE = 3,
    SPLASH_ILLUSTRATION_ZERO_PICTURE = 4
};

enum splash_display_class {
    SPLASH_PLANAR_DISPLAY = 1,
    SPLASH_CGA_DISPLAY = 2,
    SPLASH_GRAPH_MODE_ZERO = 0,
    SPLASH_GRAPH_MODE_ONE = 1
};

enum splash_resource_style {
    SPLASH_STANDARD_STYLE = 1,
    SPLASH_CGA_DRAGON_STYLE = 2,
    SPLASH_CGA_LOGO_STYLE = 3,
    SPLASH_PLANAR_DRAGON_STYLE = 4,
    SPLASH_FULL_PALETTE_STYLE = 15
};

enum splash_placement {
    SPLASH_HERCULES_LEFT_X = 150,
    SPLASH_HERCULES_LEFT_Y = 10,
    SPLASH_HERCULES_RIGHT_X = 389,
    SPLASH_HERCULES_LOGO_X = 140,
    SPLASH_HERCULES_LOGO_Y = 242,
    SPLASH_PLANAR_LEFT_X = 130,
    SPLASH_PLANAR_LEFT_Y = 30,
    SPLASH_PLANAR_RIGHT_X = 369,
    SPLASH_PLANAR_RIGHT_Y = 20,
    SPLASH_PLANAR_CGA_LOGO_X = 170,
    SPLASH_PLANAR_CGA_LOGO_Y = 270,
    SPLASH_PLANAR_LOGO_X = 120,
    SPLASH_PLANAR_LOGO_Y = 300,
    SPLASH_CGA_DRAGON_X = 35,
    SPLASH_CGA_LOGO_X = 30,
    SPLASH_CGA_LOGO_Y = 134,
    SPLASH_BORDERED_CGA_DRAGON_X = 50,
    SPLASH_BORDERED_CGA_DRAGON_Y = 25,
    SPLASH_BORDERED_CGA_LOGO_X = 325,
    SPLASH_BORDERED_CGA_LOGO_Y = 50,
    SPLASH_PLANAR_ART_X = 215,
    SPLASH_CGA_ART_X = 220,
    SPLASH_ILLUSTRATION_FOUR_Y = 38,
    SPLASH_CGA_ILLUSTRATION_FOUR_X = 221,
    SPLASH_CGA_ILLUSTRATION_FOUR_Y = 25,
    SPLASH_DEATH_Y = 23,
    SPLASH_CGA_DEATH_Y = 10,
    SPLASH_BACKGROUND_Y = 20,
    SPLASH_CGA_BACKGROUND_Y = 10,
    SPLASH_ILLUSTRATION_ZERO_Y = 20,
    SPLASH_CGA_ILLUSTRATION_ZERO_Y = 4
};

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern int near option_pictures_enabled;
extern int near video_class;
#define splash_graphics_ready option_pictures_enabled
#define splash_display_type video_class
#else
int splash_graphics_ready;
int splash_display_type;
#endif

#ifndef __clang__
extern char far *getdrivername(void);
#endif
#ifndef __clang__
extern int text_different(char far *left, char far *right);
#endif
#ifndef __clang__
extern int getgraphmode(void);
#endif
#ifndef __clang__
extern int draw_layered_viewport_border(void);
#endif
/* This historical call shape is the ABI-compatible picture-loader entry. */
#ifndef __clang__
extern int load_reaction_resource();
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif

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
    register int graph_mode;

    if (splash_graphics_ready == 0)
        return 0;
    switch (picture) {
    case SPLASH_TITLE_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY) {
            if (text_different(getdrivername(), splash_hercules) == 0) {
                load_reaction_resource(
                    splash_dragon_left, SPLASH_HERCULES_LEFT_X,
                    SPLASH_HERCULES_LEFT_Y, SPLASH_STANDARD_STYLE, 0);
                load_reaction_resource(
                    splash_dragon_right, SPLASH_HERCULES_RIGHT_X, 0,
                    SPLASH_STANDARD_STYLE, 0);
                play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
                load_reaction_resource(
                    splash_logo, SPLASH_HERCULES_LOGO_X,
                    SPLASH_HERCULES_LOGO_Y, SPLASH_STANDARD_STYLE, 0);
            } else {
                if ((graph_mode = getgraphmode()) == SPLASH_GRAPH_MODE_ONE ||
                    graph_mode == SPLASH_GRAPH_MODE_ONE ||
                    graph_mode == SPLASH_GRAPH_MODE_ZERO ||
                    graph_mode == SPLASH_GRAPH_MODE_ONE) {
                    load_reaction_resource(
                        splash_dragon_left, SPLASH_PLANAR_LEFT_X,
                        SPLASH_PLANAR_LEFT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    load_reaction_resource(
                        splash_dragon_right, SPLASH_PLANAR_RIGHT_X,
                        SPLASH_PLANAR_RIGHT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
                    load_reaction_resource(
                        splash_cga_logo, SPLASH_PLANAR_CGA_LOGO_X,
                        SPLASH_PLANAR_CGA_LOGO_Y,
                        SPLASH_FULL_PALETTE_STYLE, 0);
                } else {
                    draw_layered_viewport_border();
                    load_reaction_resource(
                        splash_dragon_left, SPLASH_PLANAR_LEFT_X,
                        SPLASH_PLANAR_LEFT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    load_reaction_resource(
                        splash_dragon_right, SPLASH_PLANAR_RIGHT_X,
                        SPLASH_PLANAR_RIGHT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
                    load_reaction_resource(
                        splash_logo, SPLASH_PLANAR_LOGO_X,
                        SPLASH_PLANAR_LOGO_Y, SPLASH_FULL_PALETTE_STYLE, 0);
                }
            }
        } else if (splash_display_type == SPLASH_CGA_DISPLAY) {
            load_reaction_resource(
                splash_cga_dragon, SPLASH_CGA_DRAGON_X, 0,
                SPLASH_CGA_DRAGON_STYLE, 0);
            play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
            load_reaction_resource(
                splash_cga_logo, SPLASH_CGA_LOGO_X, SPLASH_CGA_LOGO_Y,
                SPLASH_CGA_LOGO_STYLE, 0);
        } else {
            draw_layered_viewport_border();
            load_reaction_resource(
                splash_cga_dragon, SPLASH_BORDERED_CGA_DRAGON_X,
                SPLASH_BORDERED_CGA_DRAGON_Y, SPLASH_STANDARD_STYLE, 0);
            play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
            load_reaction_resource(
                splash_cga_logo, SPLASH_BORDERED_CGA_LOGO_X,
                SPLASH_BORDERED_CGA_LOGO_Y, SPLASH_STANDARD_STYLE, 0);
        }
        break;
    case SPLASH_ILLUSTRATION_FOUR_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_illustration_four, SPLASH_PLANAR_ART_X,
                SPLASH_ILLUSTRATION_FOUR_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_illustration_four,
                SPLASH_CGA_ILLUSTRATION_FOUR_X,
                SPLASH_CGA_ILLUSTRATION_FOUR_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    case SPLASH_DEATH_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_death, SPLASH_PLANAR_ART_X, SPLASH_DEATH_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_death, SPLASH_CGA_ART_X, SPLASH_CGA_DEATH_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    case SPLASH_BACKGROUND_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_background, SPLASH_PLANAR_ART_X,
                SPLASH_BACKGROUND_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_background, SPLASH_CGA_ART_X,
                SPLASH_CGA_BACKGROUND_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    case SPLASH_ILLUSTRATION_ZERO_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_illustration_zero, SPLASH_PLANAR_ART_X,
                SPLASH_ILLUSTRATION_ZERO_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_illustration_zero, SPLASH_CGA_ART_X,
                SPLASH_CGA_ILLUSTRATION_ZERO_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    }
    return 0;
}
