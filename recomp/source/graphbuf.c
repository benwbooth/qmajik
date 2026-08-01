/* Graphics metric and backing-buffer setup recovered from MAJIK.EXE. */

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

struct graph_buffer_state graph_buffer_state = { 0 };
static char graph_height_sample[] = "E";
static char graph_width_sample[] = "A";

extern void set_graph_buffer_mode(int mode);
extern void set_graph_text_justify(int horizontal, int vertical);
extern void set_graph_user_char_size(int first_numerator,
                                     int first_denominator,
                                     int second_numerator,
                                     int second_denominator);
extern void set_graph_text_style(int font, int direction, int size);
extern int graph_text_height(char far *text);
extern int graph_text_width(char far *text);
extern unsigned int graph_image_size(int left, int top, int right,
                                     int bottom);
extern void far *allocate_graph_bitmap(unsigned int size);
extern void far *allocate_large_graph_bitmap(long size);
extern void capture_graph_image(int left, int top, int right, int bottom,
                                void far *bitmap);

int initialize_graph_backing_buffers(void)
{
    int bitmap_size;

    set_graph_buffer_mode(4);
    graph_buffer_state.first_numerator = 0x12;
    graph_buffer_state.first_denominator = 0x30;
    set_graph_text_justify(0, 2);
    set_graph_user_char_size(1, 1, 1, 1);
    set_graph_text_style(0, 0, 0);
    set_graph_user_char_size(
        graph_buffer_state.first_numerator,
        graph_buffer_state.first_denominator,
        graph_buffer_state.second_numerator,
        graph_buffer_state.second_denominator);
    set_graph_text_style(0, 0, 0);

    graph_buffer_state.column_scale =
        graph_text_height(graph_height_sample) + 1;
    graph_buffer_state.row_scale = graph_text_width(graph_width_sample) + 1;
    graph_buffer_state.display_columns = graph_buffer_state.column_scale;
    graph_buffer_state.display_rows = graph_buffer_state.row_scale;

    bitmap_size = graph_image_size(0, 0, 9, 9);
    graph_buffer_state.primary_bitmap =
        allocate_graph_bitmap(bitmap_size);
    bitmap_size = graph_image_size(
        0, 0, graph_buffer_state.display_rows,
        graph_buffer_state.display_columns / 2 + 5);
    graph_buffer_state.secondary_bitmap =
        allocate_graph_bitmap(bitmap_size);
    capture_graph_image(1, 1, 9, 9,
                        graph_buffer_state.primary_bitmap);
    capture_graph_image(
        1, 1, graph_buffer_state.display_rows,
        graph_buffer_state.display_columns / 2 + 5,
        graph_buffer_state.secondary_bitmap);
    bitmap_size = graph_image_size(
        0, 0, graph_buffer_state.display_rows * 30,
        (graph_buffer_state.display_columns / 2 + 5) * 5 - 1);
    graph_buffer_state.large_bitmap =
        allocate_large_graph_bitmap((long)bitmap_size);

    set_graph_buffer_mode(0);
    graph_buffer_state.first_numerator = 0x11;
    graph_buffer_state.first_denominator = 0x72;
    set_graph_text_justify(0, 2);
    set_graph_user_char_size(1, 1, 1, 1);
    set_graph_text_style(0, 0, 0);
    set_graph_user_char_size(
        graph_buffer_state.first_numerator,
        graph_buffer_state.first_denominator,
        graph_buffer_state.second_numerator,
        graph_buffer_state.second_denominator);
    set_graph_text_style(0, 0, 0);
    graph_buffer_state.column_scale = 9;
    graph_buffer_state.row_scale = 9;
    return 0;
}
