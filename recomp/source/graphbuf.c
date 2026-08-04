/* Graphics metric and backing-buffer setup recovered from MAJIK.EXE. */

#ifdef QMAJIK_TEXT_TRANSLATION_UNIT
extern void far * near first_local_pointer;
extern void far * near second_local_pointer;
extern void far * near third_local_pointer;
extern int near viewport_left;
extern int near viewport_top;
extern int near viewport_right;
extern int near viewport_bottom;
extern int near cell_width;
extern int near cell_height;
extern int near resource_stride;
extern int near panel_rows;
extern char near first_driver_name[];

/* The original reuses characters already present in the title/driver
   text: continue_line+22 is the final 'E' of the HIT-ANY-KEY line and
   first_driver_name+2 the 'A' of "CGA". */
#define graph_height_sample (continue_line + 22)
#define graph_width_sample (first_driver_name + 2)
#else
/*
 * Standalone stand-in for the c362 display-setup data segment (base
 * flat 0x51940); the umbrella TU uses the real gfxinit.c variables
 * instead.  Fields are named for what the aliased code stores in
 * them; note the stand-in keeps the two cell metrics and their
 * copies at each other's offsets relative to the TU layout.
 */
struct graph_buffer_state {
    char options_and_glyph_remap[0x124];
    void far *wipe_tile;
    int view_left;
    int view_top;
    int view_right;
    int view_bottom;
    char picture_and_layer_table[0x83d];
    void far *region_buffer;
    char video_class_and_tiles[0x1a];
    int step_down;
    char region_squares[2];
    void far *wipe_image;
    int message_x;
    char char_width_and_colours[0x0e];
    int step_across;
    char spare_colour_bytes[4];
    int char_height;
};

struct graph_buffer_state graph_buffer_state = {0};
static char graph_height_sample[] = "E";
static char graph_width_sample[] = "A";
#define first_local_pointer graph_buffer_state.wipe_tile
#define second_local_pointer graph_buffer_state.region_buffer
#define third_local_pointer graph_buffer_state.wipe_image
#define viewport_left graph_buffer_state.view_left
#define viewport_top graph_buffer_state.view_top
#define viewport_right graph_buffer_state.view_right
#define viewport_bottom graph_buffer_state.view_bottom
#define cell_width graph_buffer_state.step_across
#define cell_height graph_buffer_state.step_down
#define resource_stride graph_buffer_state.message_x
#define panel_rows graph_buffer_state.char_height
#endif

extern void setgraphmode(int mode);
extern void settextjustify(int horizontal, int vertical);
extern void setusercharsize(int first_numerator,
                            int first_denominator,
                            int second_numerator,
                            int second_denominator);
extern void settextstyle(int font, int direction, int size);
extern int textheight(char far *text);
extern int textwidth(char far *text);
extern unsigned int imagesize(int left, int top, int right,
                              int bottom);
extern void far *malloc(unsigned int size);
extern void far *farmalloc(long size);
extern void getimage(int left, int top, int right, int bottom,
                     void far *bitmap);

/*
 * CGA-colour companion to initialize_graphics_resources: switch to
 * graph mode 4 (the 640x200 layout), measure the character cell from
 * the sample letters, allocate the wipe-tile, 9x9 cell, and region
 * images for that layout, then return to mode 0 with the 9x9 cell.
 */
int initialize_graph_backing_buffers(void)
{
    int bitmap_size;

    setgraphmode(4);
    viewport_left = 0x12;
    viewport_right = 0x30;
    settextjustify(0, 2);
    setusercharsize(1, 1, 1, 1);
    settextstyle(0, 0, 0);
    setusercharsize(
        viewport_left, viewport_right, viewport_top, viewport_bottom);
    settextstyle(0, 0, 0);

    cell_height = textheight(graph_height_sample) + 1;
    cell_width = textwidth(graph_width_sample) + 1;
    panel_rows = cell_height;
    resource_stride = cell_width;

    bitmap_size = imagesize(0, 0, 9, 9);
    third_local_pointer = malloc(bitmap_size);
    bitmap_size = imagesize(
        0, 0, resource_stride, panel_rows / 2 + 5);
    first_local_pointer = malloc(bitmap_size);
    getimage(1, 1, 9, 9,
             third_local_pointer);
    getimage(
        1, 1, resource_stride, panel_rows / 2 + 5,
        first_local_pointer);
    bitmap_size = imagesize(
        0, 0, resource_stride * 30,
        (panel_rows / 2 + 5) * 5 - 1);
    second_local_pointer = farmalloc((long)bitmap_size);

    setgraphmode(0);
    viewport_left = 0x11;
    viewport_right = 0x72;
    settextjustify(0, 2);
    setusercharsize(1, 1, 1, 1);
    settextstyle(0, 0, 0);
    setusercharsize(
        viewport_left, viewport_right, viewport_top, viewport_bottom);
    settextstyle(0, 0, 0);
    cell_height = 9;
    cell_width = 9;
    return 0;
}
