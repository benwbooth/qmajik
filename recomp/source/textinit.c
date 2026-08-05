#include "qapi.h"
#include "gstate.h"
/* Graphics text-layout initialization recovered from MAJIK.EXE. */

#ifndef QMAJIK_TEXTINIT_COMMON
#define QMAJIK_TEXTINIT_COMMON

enum text_layout_rule {
    TEXT_LAYOUT_CGA_COLOUR_CLASS = 2,
    TEXT_LAYOUT_NORMAL_GRAPH_MODE = 0,
    TEXT_LAYOUT_ALTERNATE_GRAPH_MODE = 4,
    TEXT_LAYOUT_NORMAL_LINE_LIMIT = 35,
    TEXT_LAYOUT_ALTERNATE_LINE_LIMIT = 60,
    TEXT_LAYOUT_NORMAL_FRAME_NUMERATOR = 17,
    TEXT_LAYOUT_NORMAL_FRAME_DENOMINATOR = 114,
    TEXT_LAYOUT_ALTERNATE_FRAME_NUMERATOR = 18,
    TEXT_LAYOUT_ALTERNATE_FRAME_DENOMINATOR = 48,
    TEXT_LAYOUT_LEFT_JUSTIFIED = 0,
    TEXT_LAYOUT_VERTICALLY_CENTRED = 2,
    TEXT_LAYOUT_SCALE_UNIT = 1,
    TEXT_LAYOUT_DEFAULT_FONT = 0,
    TEXT_LAYOUT_HORIZONTAL_TEXT = 0,
    TEXT_LAYOUT_DEFAULT_TEXT_SIZE = 0,
    TEXT_LAYOUT_FIXED_CELL_PIXELS = 9,
    TEXT_LAYOUT_NORMAL_REGION_SQUARES = 35,
    TEXT_LAYOUT_NORMAL_RUN_LIMIT = 78,
    TEXT_LAYOUT_ALTERNATE_REGION_SQUARES = 30,
    TEXT_LAYOUT_ALTERNATE_RUN_LIMIT = 53,
    TEXT_LAYOUT_HEIGHT_SAMPLE_OFFSET = 22,
    TEXT_LAYOUT_WIDTH_SAMPLE_OFFSET = 2
};

#ifndef __clang__
extern void setgraphmode(int mode);
#endif
#ifndef __clang__
extern void settextjustify(int horizontal, int vertical);
#endif
#ifndef __clang__
extern void settextstyle(int font, int direction, int size);
#endif
#ifndef __clang__
extern void setusercharsize(int first_numerator, int first_denominator,
                            int second_numerator, int second_denominator);
#endif
#ifndef __clang__
extern int textheight(char far *text);
#endif
#ifndef __clang__
extern int textwidth(char far *text);
#endif
#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
#else
#ifndef __clang__
extern void draw_layered_viewport_border(void);
#endif
#endif

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
/* Semantic aliases for the gfxinit.c display globals shared by both
   mode-switch bodies. */
extern int near video_class;
extern int near message_line_limit;
extern void far * near mode_run_image;
extern void far * near mode_region_image;
extern int near viewport_left;
extern int near viewport_top;
extern int near viewport_right;
extern int near viewport_bottom;
extern void far * near mode_cell_wipe_image;
extern int near char_height;
extern int near message_x;
extern int near step_down;
extern int near step_across;
extern int near region_squares;
extern int near run_limit;
extern char near cga_driver_name[];
#define layout_video_class video_class
#define view_frame_left viewport_left
#define view_frame_top viewport_top
#define view_frame_right viewport_right
#define view_frame_bottom viewport_bottom
#define layout_character_height char_height
#define layout_message_x message_x
#define layout_step_down step_down
#define layout_step_across step_across
#define layout_region_squares region_squares
#define layout_run_limit run_limit
#define text_height_sample \
    (continue_line + TEXT_LAYOUT_HEIGHT_SAMPLE_OFFSET)
#define text_width_sample \
    (cga_driver_name + TEXT_LAYOUT_WIDTH_SAMPLE_OFFSET)
#else
int layout_video_class;
int message_line_limit;
void far *mode_run_image;
void far *mode_region_image;
int view_frame_left;
int view_frame_top;
int view_frame_right;
int view_frame_bottom;
void far *mode_cell_wipe_image;
int layout_character_height;
int layout_message_x;
int layout_step_down;
int layout_step_across;
int layout_region_squares;
int layout_run_limit;
char text_height_sample[] = "E";
char text_width_sample[] = "A";
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/*
 * When the video class is CGA colour, switch the text layout to graph
 * mode 0 (320x200 colour): 35-character lines, fixed 9x9 cell,
 * measured text metrics, and swap the game's run/region/wipe images
 * for the mode-local set kept in gfxinit.c.
 */
int initialize_graphics_text_layout(void)
{
    void far *image_to_swap;

    if (layout_video_class == TEXT_LAYOUT_CGA_COLOUR_CLASS) {
        setgraphmode(TEXT_LAYOUT_NORMAL_GRAPH_MODE);
        message_line_limit = TEXT_LAYOUT_NORMAL_LINE_LIMIT;
        view_frame_left = TEXT_LAYOUT_NORMAL_FRAME_NUMERATOR;
        view_frame_right = TEXT_LAYOUT_NORMAL_FRAME_DENOMINATOR;
        settextjustify(TEXT_LAYOUT_LEFT_JUSTIFIED,
                       TEXT_LAYOUT_VERTICALLY_CENTRED);
        setusercharsize(TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT,
                        TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT);
        settextstyle(TEXT_LAYOUT_DEFAULT_FONT, TEXT_LAYOUT_HORIZONTAL_TEXT,
                     TEXT_LAYOUT_DEFAULT_TEXT_SIZE);
        setusercharsize(view_frame_left, view_frame_right,
                        view_frame_top, view_frame_bottom);
        layout_step_down = TEXT_LAYOUT_FIXED_CELL_PIXELS;
        layout_step_across = TEXT_LAYOUT_FIXED_CELL_PIXELS;
        layout_character_height = textheight(text_height_sample) + 1;
        layout_message_x = textwidth(text_width_sample) + 1;

        image_to_swap = shared_game_state.view_wipe_image;
        shared_game_state.view_wipe_image = mode_cell_wipe_image;
        mode_cell_wipe_image = image_to_swap;

        image_to_swap = shared_game_state.view_run_image;
        shared_game_state.view_run_image = mode_run_image;
        mode_run_image = image_to_swap;

        image_to_swap = shared_game_state.view_region_buffer;
        shared_game_state.view_region_buffer = mode_region_image;
        mode_region_image = image_to_swap;

        layout_region_squares = TEXT_LAYOUT_NORMAL_REGION_SQUARES;
        layout_run_limit = TEXT_LAYOUT_NORMAL_RUN_LIMIT;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/*
 * The reverse switch: back to graph mode 4 (640x200), 60-character
 * lines, cell measured from the sample letters, the image sets
 * swapped back, and the layered border redrawn
 * (draw_layered_viewport_border is draw_layered_viewport_border).
 */
int initialize_alternate_text_layout(void)
{
    void far *image_to_swap;

    if (layout_video_class == TEXT_LAYOUT_CGA_COLOUR_CLASS) {
        setgraphmode(TEXT_LAYOUT_ALTERNATE_GRAPH_MODE);
        message_line_limit = TEXT_LAYOUT_ALTERNATE_LINE_LIMIT;
        view_frame_left = TEXT_LAYOUT_ALTERNATE_FRAME_NUMERATOR;
        view_frame_right = TEXT_LAYOUT_ALTERNATE_FRAME_DENOMINATOR;
        settextjustify(TEXT_LAYOUT_LEFT_JUSTIFIED,
                       TEXT_LAYOUT_VERTICALLY_CENTRED);
        setusercharsize(TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT,
                        TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT);
        settextstyle(TEXT_LAYOUT_DEFAULT_FONT, TEXT_LAYOUT_HORIZONTAL_TEXT,
                     TEXT_LAYOUT_DEFAULT_TEXT_SIZE);
        setusercharsize(view_frame_left, view_frame_right,
                        view_frame_top, view_frame_bottom);
        layout_step_down = textheight(text_height_sample) + 1;
        layout_step_across = textwidth(text_width_sample) + 1;
        layout_character_height = layout_step_down;
        layout_message_x = layout_step_across;

        image_to_swap = shared_game_state.view_wipe_image;
        shared_game_state.view_wipe_image = mode_cell_wipe_image;
        mode_cell_wipe_image = image_to_swap;

        image_to_swap = shared_game_state.view_run_image;
        shared_game_state.view_run_image = mode_run_image;
        mode_run_image = image_to_swap;

        image_to_swap = shared_game_state.view_region_buffer;
        shared_game_state.view_region_buffer = mode_region_image;
        mode_region_image = image_to_swap;

        layout_region_squares = TEXT_LAYOUT_ALTERNATE_REGION_SQUARES;
        layout_run_limit = TEXT_LAYOUT_ALTERNATE_RUN_LIMIT;
        draw_layered_viewport_border();
    }
    return 0;
}
#endif
