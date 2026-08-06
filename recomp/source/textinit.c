#include "qapi.h"
#include "gstate.h"
/* Graphics text-layout initialization recovered from MAJIK.EXE. */

#include "textinit.h"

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
