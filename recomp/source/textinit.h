#ifndef QMAJIK_TEXT_LAYOUT_INTERNALS_H
#define QMAJIK_TEXT_LAYOUT_INTERNALS_H

#include "gfxdata.h"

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
    (title_continue_line + TEXT_LAYOUT_HEIGHT_SAMPLE_OFFSET)
#define text_width_sample \
    (cga_driver_name + TEXT_LAYOUT_WIDTH_SAMPLE_OFFSET)

#endif
