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

/* The original reuses characters already present in the title/driver text. */
#define graph_height_sample (continue_line + 22)
#define graph_width_sample (first_driver_name + 2)
#else
struct graph_buffer_state {
    char unused_0000[0x124];
    void far *secondary_bitmap;
    int first_numerator;
    int second_numerator;
    int first_denominator;
    int second_denominator;
    char unused_0130[0x83d];
    void far *large_bitmap;
    char unused_0971[0x1a];
    int row_scale;
    char unused_098d[2];
    void far *primary_bitmap;
    int display_rows;
    char unused_0995[0x0e];
    int column_scale;
    char unused_09a5[4];
    int display_columns;
};

struct graph_buffer_state graph_buffer_state = {0};
static char graph_height_sample[] = "E";
static char graph_width_sample[] = "A";
#define first_local_pointer graph_buffer_state.secondary_bitmap
#define second_local_pointer graph_buffer_state.large_bitmap
#define third_local_pointer graph_buffer_state.primary_bitmap
#define viewport_left graph_buffer_state.first_numerator
#define viewport_top graph_buffer_state.second_numerator
#define viewport_right graph_buffer_state.first_denominator
#define viewport_bottom graph_buffer_state.second_denominator
#define cell_width graph_buffer_state.column_scale
#define cell_height graph_buffer_state.row_scale
#define resource_stride graph_buffer_state.display_rows
#define panel_rows graph_buffer_state.display_columns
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
