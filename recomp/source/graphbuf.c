#include "qapi.h"
#include "gfxdata.h"
/* Graphics metric and backing-buffer setup recovered from MAJIK.EXE. */

enum graph_buffer_layout {
    GRAPH_BUFFER_OPTIONS_AND_REMAP_BYTES = 292,
    GRAPH_BUFFER_LAYER_TABLE_BYTES = 2109,
    GRAPH_BUFFER_VIDEO_AND_TILE_BYTES = 26,
    GRAPH_BUFFER_REGION_SQUARE_BYTES = 2,
    GRAPH_BUFFER_COLOUR_METRIC_BYTES = 14,
    GRAPH_BUFFER_CLEARED_COLOUR_BYTES = 4
};

enum graph_buffer_rule {
    GRAPH_BUFFER_CGA_COLOUR_MODE = 4,
    GRAPH_BUFFER_NORMAL_MODE = 0,
    GRAPH_BUFFER_TEXT_LEFT = 0,
    GRAPH_BUFFER_TEXT_CENTRED = 2,
    GRAPH_BUFFER_SCALE_UNIT = 1,
    GRAPH_BUFFER_DEFAULT_FONT = 0,
    GRAPH_BUFFER_HORIZONTAL_TEXT = 0,
    GRAPH_BUFFER_DEFAULT_TEXT_SIZE = 0,
    GRAPH_BUFFER_TALL_FRAME_NUMERATOR = 18,
    GRAPH_BUFFER_TALL_FRAME_DENOMINATOR = 48,
    GRAPH_BUFFER_WIDE_FRAME_NUMERATOR = 17,
    GRAPH_BUFFER_WIDE_FRAME_DENOMINATOR = 114,
    GRAPH_BUFFER_CELL_MAX_COORDINATE = 9,
    GRAPH_BUFFER_CELL_INSET = 1,
    GRAPH_BUFFER_CHARACTER_HEIGHT_DIVISOR = 2,
    GRAPH_BUFFER_MESSAGE_TOP_PADDING = 5,
    GRAPH_BUFFER_REGION_COLUMNS = 30,
    GRAPH_BUFFER_MESSAGE_LINES = 5,
    GRAPH_BUFFER_REGION_BOTTOM_ADJUSTMENT = 1,
    GRAPH_BUFFER_FIXED_CELL_PIXELS = 9,
    GRAPH_BUFFER_HEIGHT_SAMPLE_OFFSET = 22,
    GRAPH_BUFFER_WIDTH_SAMPLE_OFFSET = 2
};

extern void far * near mode_run_image;
extern void far * near mode_region_image;
extern void far * near mode_cell_wipe_image;
extern int near viewport_left;
extern int near viewport_top;
extern int near viewport_right;
extern int near viewport_bottom;
extern int near step_across;
extern int near step_down;
extern int near message_x;
extern int near char_height;
extern char near cga_driver_name[];

/* The original reuses characters already present in the title/driver
   text: continue_line+22 is the final 'E' of the HIT-ANY-KEY line and
   cga_driver_name+2 the 'A' of "CGA". */
#define graph_height_sample \
    (title_continue_line + GRAPH_BUFFER_HEIGHT_SAMPLE_OFFSET)
#define graph_width_sample \
    (cga_driver_name + GRAPH_BUFFER_WIDTH_SAMPLE_OFFSET)


/*
 * CGA-colour companion to initialize_graphics_resources: switch to
 * graph mode 4 (the 640x200 layout), measure the character cell from
 * the sample letters, allocate the wipe-tile, 9x9 cell, and region
 * images for that layout, then return to mode 0 with the 9x9 cell.
 */
int initialize_graph_backing_buffers(void)
{
    int bitmap_size;

    setgraphmode(GRAPH_BUFFER_CGA_COLOUR_MODE);
    viewport_left = GRAPH_BUFFER_TALL_FRAME_NUMERATOR;
    viewport_right = GRAPH_BUFFER_TALL_FRAME_DENOMINATOR;
    settextjustify(GRAPH_BUFFER_TEXT_LEFT, GRAPH_BUFFER_TEXT_CENTRED);
    setusercharsize(GRAPH_BUFFER_SCALE_UNIT, GRAPH_BUFFER_SCALE_UNIT,
                    GRAPH_BUFFER_SCALE_UNIT, GRAPH_BUFFER_SCALE_UNIT);
    settextstyle(GRAPH_BUFFER_DEFAULT_FONT, GRAPH_BUFFER_HORIZONTAL_TEXT,
                 GRAPH_BUFFER_DEFAULT_TEXT_SIZE);
    setusercharsize(
        viewport_left, viewport_right, viewport_top, viewport_bottom);
    settextstyle(GRAPH_BUFFER_DEFAULT_FONT, GRAPH_BUFFER_HORIZONTAL_TEXT,
                 GRAPH_BUFFER_DEFAULT_TEXT_SIZE);

    step_down = textheight(graph_height_sample) + 1;
    step_across = textwidth(graph_width_sample) + 1;
    char_height = step_down;
    message_x = step_across;

    bitmap_size = imagesize(0, 0, GRAPH_BUFFER_CELL_MAX_COORDINATE,
                            GRAPH_BUFFER_CELL_MAX_COORDINATE);
    mode_cell_wipe_image = malloc(bitmap_size);
    bitmap_size = imagesize(
        0, 0, message_x,
        char_height / GRAPH_BUFFER_CHARACTER_HEIGHT_DIVISOR +
            GRAPH_BUFFER_MESSAGE_TOP_PADDING);
    mode_run_image = malloc(bitmap_size);
    getimage(GRAPH_BUFFER_CELL_INSET, GRAPH_BUFFER_CELL_INSET,
             GRAPH_BUFFER_CELL_MAX_COORDINATE,
             GRAPH_BUFFER_CELL_MAX_COORDINATE,
             mode_cell_wipe_image);
    getimage(
        GRAPH_BUFFER_CELL_INSET, GRAPH_BUFFER_CELL_INSET, message_x,
        char_height / GRAPH_BUFFER_CHARACTER_HEIGHT_DIVISOR +
            GRAPH_BUFFER_MESSAGE_TOP_PADDING,
        mode_run_image);
    bitmap_size = imagesize(
        0, 0, message_x * GRAPH_BUFFER_REGION_COLUMNS,
        (char_height / GRAPH_BUFFER_CHARACTER_HEIGHT_DIVISOR +
         GRAPH_BUFFER_MESSAGE_TOP_PADDING) * GRAPH_BUFFER_MESSAGE_LINES -
            GRAPH_BUFFER_REGION_BOTTOM_ADJUSTMENT);
    mode_region_image = farmalloc((long)bitmap_size);

    setgraphmode(GRAPH_BUFFER_NORMAL_MODE);
    viewport_left = GRAPH_BUFFER_WIDE_FRAME_NUMERATOR;
    viewport_right = GRAPH_BUFFER_WIDE_FRAME_DENOMINATOR;
    settextjustify(GRAPH_BUFFER_TEXT_LEFT, GRAPH_BUFFER_TEXT_CENTRED);
    setusercharsize(GRAPH_BUFFER_SCALE_UNIT, GRAPH_BUFFER_SCALE_UNIT,
                    GRAPH_BUFFER_SCALE_UNIT, GRAPH_BUFFER_SCALE_UNIT);
    settextstyle(GRAPH_BUFFER_DEFAULT_FONT, GRAPH_BUFFER_HORIZONTAL_TEXT,
                 GRAPH_BUFFER_DEFAULT_TEXT_SIZE);
    setusercharsize(
        viewport_left, viewport_right, viewport_top, viewport_bottom);
    settextstyle(GRAPH_BUFFER_DEFAULT_FONT, GRAPH_BUFFER_HORIZONTAL_TEXT,
                 GRAPH_BUFFER_DEFAULT_TEXT_SIZE);
    step_down = GRAPH_BUFFER_FIXED_CELL_PIXELS;
    step_across = GRAPH_BUFFER_FIXED_CELL_PIXELS;
    return 0;
}
