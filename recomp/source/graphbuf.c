#include "qapi.h"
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

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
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
    (continue_line + GRAPH_BUFFER_HEIGHT_SAMPLE_OFFSET)
#define graph_width_sample \
    (cga_driver_name + GRAPH_BUFFER_WIDTH_SAMPLE_OFFSET)
#else
/*
 * Standalone stand-in for the c362 display-setup data segment (base
 * flat 0x51940); the umbrella TU uses the real gfxinit.c variables
 * instead.  Fields are named for what the aliased code stores in
 * them; note the stand-in keeps the two cell metrics and their
 * copies at each other's offsets relative to the TU layout.
 */
struct graph_buffer_state {
    char options_and_glyph_remap[GRAPH_BUFFER_OPTIONS_AND_REMAP_BYTES];
    void far *wipe_tile;
    int view_left;
    int view_top;
    int view_right;
    int view_bottom;
    char picture_and_layer_table[GRAPH_BUFFER_LAYER_TABLE_BYTES];
    void far *region_buffer;
    char video_class_and_tiles[GRAPH_BUFFER_VIDEO_AND_TILE_BYTES];
    int step_down;
    char region_squares[GRAPH_BUFFER_REGION_SQUARE_BYTES];
    void far *wipe_image;
    int message_x;
    char char_width_and_colours[GRAPH_BUFFER_COLOUR_METRIC_BYTES];
    int step_across;
    char cleared_colour_words[GRAPH_BUFFER_CLEARED_COLOUR_BYTES];
    int char_height;
};

struct graph_buffer_state graph_buffer_state = {0};
static char graph_height_sample[] = "E";
static char graph_width_sample[] = "A";
#define mode_run_image graph_buffer_state.wipe_tile
#define mode_region_image graph_buffer_state.region_buffer
#define mode_cell_wipe_image graph_buffer_state.wipe_image
#define viewport_left graph_buffer_state.view_left
#define viewport_top graph_buffer_state.view_top
#define viewport_right graph_buffer_state.view_right
#define viewport_bottom graph_buffer_state.view_bottom
#define step_across graph_buffer_state.step_across
#define step_down graph_buffer_state.step_down
#define message_x graph_buffer_state.message_x
#define char_height graph_buffer_state.char_height
#endif

#ifndef __clang__
extern void setgraphmode(int mode);
#endif
#ifndef __clang__
extern void settextjustify(int horizontal, int vertical);
#endif
#ifndef __clang__
extern void setusercharsize(int first_numerator,
                            int first_denominator,
                            int second_numerator,
                            int second_denominator);
#endif
#ifndef __clang__
extern void settextstyle(int font, int direction, int size);
#endif
#ifndef __clang__
extern int textheight(char far *text);
#endif
#ifndef __clang__
extern int textwidth(char far *text);
#endif
#ifndef __clang__
extern unsigned int imagesize(int left, int top, int right,
                              int bottom);
#endif
#ifndef __clang__
extern void far *malloc(unsigned int size);
#endif
#ifndef __clang__
extern void far *farmalloc(long size);
#endif
#ifndef __clang__
extern void getimage(int left, int top, int right, int bottom,
                     void far *bitmap);
#endif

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
