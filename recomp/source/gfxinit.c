/*
 * Byte-exact Turbo C recovery of MAJIK+0x3625B (3E35:000B).
 *
 * Graphics-driver setup, display geometry selection, and allocation of the
 * reusable screen-image buffers.  This is ordinary C; the executable is the
 * authority for types, evaluation order, and control flow.
 */

typedef unsigned int word;

extern long clock(void);
extern void init_graphics(int far *driver, int far *mode,
                          char far *driver_path);
extern int graphics_result(void);
extern char far *graphics_error_message(int error);
extern void show_startup_error(char far *format, ...);
extern void terminate_program(int status);
extern char far *current_graphics_driver(void);
extern int compare_far_text(char far *left, char far *right);
extern int read_key(void);
extern void configure_special_display(void);
extern void configure_display_geometry(void);
extern int format_far_text(char far *destination, char far *format, ...);
extern int current_graphics_mode(void);
extern void set_text_placement(int horizontal, int vertical);
extern void draw_solid_rectangle(int left, int top, int right, int bottom);
extern void set_text_style(int font, int direction, int size);
extern void set_write_mode(int mode);
extern void begin_graphics_drawing(void);
extern void set_graphics_colour(int colour);
extern int graphics_image_size(int left, int top, int right, int bottom);
extern void append_text(char far *destination, char far *source);
extern void copy_text(char far *destination, char far *source);
extern int open_graphics_resource(char far *path, int flags, int mode);
extern void restore_text_display(int mode);
extern void draw_text_at(int x, int y, char far *text);
extern void release_graphics_driver(void);
extern void far *allocate_far_memory(long bytes);
extern void read_graphics_resource(int handle, void far *destination,
                                   int bytes);
extern void close_graphics_resource(int handle);
extern void far *allocate_graphics_image(int bytes);
extern void capture_graphics_image(int left, int top, int right, int bottom,
                                   void far *destination);
extern int draw_far_text(char far *text);

char graphics_driver_path[] = "";
char graphics_error_format[] = "";
char graphics_error_suffix[] = "";
char first_driver_name[] = "";
char second_driver_name[] = "";
char resource_name_format[] = "";
char first_resource_name[] = "";
char second_resource_name[] = "";
char third_resource_name[] = "";
char fourth_resource_name[] = "";
char graphics_resource_path[] = "";
char graphics_resource_name[] = "";
char first_resource_error[] = "";
char second_resource_error[] = "";
extern char far external_resource_prefix[];

int delay_scale;
int graphics_error_state;
int alternate_adapter_value;
int viewport_left;
int viewport_right;
int viewport_top;
int viewport_bottom;
int display_kind;
int panel_width;
int map_width;
int cell_height;
int cell_width;
int text_row_height;
int map_rows;
int panel_rows;
int text_colour;
int display_value_099b;
int display_value_09a1;
int display_value_0999;
int display_value_09ad;
int display_value_09a7;
int display_value_0997;
int resource_stride;
void far *temporary_image;
void far *startup_images[6];
extern void far *wipe_image;
extern void far *secondary_image;
extern void far *cursor_image;

int initialize_graphics_resources(void)
{
    int resource_handle;
    int index;
    char far *driver_name;
    int error;
    int graphics_driver;
    int graphics_mode;
    char far *comparison_name[1];
    int image_bytes;
    int final_image_bytes;
    long start_time;
    long end_time;
    register unsigned spin;
    register int detected_mode;

    start_time = clock();
    for (spin = 0; spin < 50000U; ++spin)
        ;
    for (spin = 0; spin < 50000U; ++spin)
        ;
    for (spin = 0; spin < 50000U; ++spin)
        ;
    for (spin = 0; spin < 50000U; ++spin)
        ;
    for (spin = 0; spin < 50000U; ++spin)
        ;
    end_time = clock();

    spin = (unsigned)(end_time - start_time);
    if (spin >= 20)
        delay_scale = 20;
    else if (spin >= 16)
        delay_scale = 17;
    else if (spin >= 12)
        delay_scale = 5;
    else if (spin >= 7)
        delay_scale = 3;
    else if (spin >= 3)
        delay_scale = 2;
    else
        delay_scale = 1;

    graphics_driver = 0;
    init_graphics(&graphics_driver, &graphics_mode, graphics_driver_path);
    error = graphics_result();
    if (error != 0) {
        show_startup_error(graphics_error_format,
                           graphics_error_message(error));
        show_startup_error(graphics_error_suffix);
        terminate_program(1);
    }

    driver_name = current_graphics_driver();
    comparison_name[0] = first_driver_name;
    if (compare_far_text(driver_name, comparison_name[0]) == 0) {
        graphics_error_state = 1;
        show_startup_error(second_driver_name);
        if (read_key() == 0x79) {
            alternate_adapter_value = 0x23;
            restore_text_display(0);
            viewport_left = 0x11;
            viewport_right = 0x72;
            viewport_top = 10;
            viewport_bottom = 0x2c;
            display_kind = 2;
            text_row_height = 0x4e;
            map_rows = 0x23;
            cell_height = 9;
            cell_width = 9;
            configure_special_display();
            format_far_text(graphics_resource_path, resource_name_format,
                            first_resource_name);
            panel_width = 3;
            map_width = 2;
        } else {
            viewport_left = 0x12;
            viewport_right = 0x30;
            viewport_top = 10;
            viewport_bottom = 0x2c;
            text_row_height = 0x35;
            map_rows = 0x1e;
            cell_height = 9;
            cell_width = 0x15;
            display_kind = 0;
            format_far_text(graphics_resource_path, resource_name_format,
                            second_resource_name);
            panel_width = 1;
            map_width = 1;
        }
        panel_rows = 1;
        configure_display_geometry();
        display_value_099b = 0;
        display_value_09a1 = 0;
        display_value_0999 = 0;
        display_value_09ad = 0;
        text_colour = 3;
        display_value_09a7 = 0;
        display_value_0997 = 0;
    }

    comparison_name[0] = third_resource_name;
    if (compare_far_text(driver_name, comparison_name[0]) == 0) {
        display_kind = 1;
        viewport_left = 0x11;
        viewport_right = 0x30;
        viewport_top = 6;
        if ((detected_mode = current_graphics_mode()) == 1 ||
            detected_mode == 0 ||
            detected_mode == 1 || detected_mode == 1)
            viewport_bottom = 0x0f;
        else
            viewport_bottom = 10;

        if (detected_mode == 0) {
            display_value_099b = 0;
            display_value_09a1 = 0;
            display_value_0999 = 0;
            display_value_09ad = 0;
            text_colour = 1;
            display_value_09a7 = 0;
            display_value_0997 = 0;
        } else if (detected_mode == 1) {
            display_value_099b = 0;
            display_value_09a1 = 0;
            display_value_0999 = 0;
            display_value_09ad = 0;
            text_colour = 0x0f;
            display_value_09a7 = 0;
            display_value_0997 = 0;
            cell_height = 0x10;
            cell_width = 0x14;
            format_far_text(graphics_resource_path, resource_name_format,
                            third_resource_name);
            configure_display_geometry();
        } else {
            display_value_099b = 0;
            display_value_09a1 = 0;
            display_value_0999 = 0;
            display_value_09ad = 0;
            text_colour = 0x0f;
            display_value_09a7 = 0;
            display_value_0997 = 0;
            cell_height = 0x17;
            cell_width = 0x14;
            format_far_text(graphics_resource_path, resource_name_format,
                            fourth_resource_name);
            configure_display_geometry();
        }
        text_row_height = 0x35;
        map_rows = 0x1f;
    }

    set_text_placement(0, 2);
    draw_solid_rectangle(1, 1, 1, 1);
    set_text_style(0, 0, 0);
    draw_solid_rectangle(viewport_left, viewport_right,
                         viewport_top, viewport_bottom);
    panel_rows = cell_height;
    if (display_kind != 2)
        resource_stride = cell_width / 2;
    else
        resource_stride = cell_width;

    set_write_mode(0);
    begin_graphics_drawing();
    set_graphics_colour(text_colour);
    image_bytes = graphics_image_size(0, 0, cell_width, cell_height);
    format_far_text(external_resource_prefix, resource_name_format,
                    graphics_resource_name);
    append_text(external_resource_prefix, graphics_resource_name);
    resource_handle = open_graphics_resource(external_resource_prefix,
                                             0x8004, 0x180);
    if (resource_handle == -1) {
        set_text_style(0, 0, 0);
        copy_text(external_resource_prefix, first_resource_error);
        draw_text_at(1, 1, external_resource_prefix);
        copy_text(external_resource_prefix, second_resource_error);
        draw_text_at(1, 2, external_resource_prefix);
        release_graphics_driver();
        terminate_program(1);
    }

    for (index = 0; index < 6; ++index) {
        temporary_image = allocate_far_memory((long)image_bytes);
        read_graphics_resource(resource_handle, temporary_image, image_bytes);
        startup_images[index] = temporary_image;
    }
    close_graphics_resource(resource_handle);
    wipe_image = allocate_graphics_image(image_bytes);

    image_bytes = graphics_image_size(0, 0, resource_stride,
                                      panel_rows / 2 + 5);
    secondary_image = allocate_graphics_image(image_bytes);
    capture_graphics_image(1, 1, cell_width, cell_height, wipe_image);
    capture_graphics_image(1, 1, resource_stride,
                           panel_rows / 2 + 5, secondary_image);
    text_colour = draw_far_text(first_driver_name) + 1;
    if (display_kind == 0)
        map_rows = 0x1e;
    else if (display_kind == 2)
        map_rows = 0x23;
    else
        map_rows = 0x1f;

    final_image_bytes = graphics_image_size(
        0, 0, cell_width * map_rows, (panel_rows / 2 + 5) * 5 - 1);
    cursor_image = allocate_far_memory((long)final_image_bytes);
    return 0;
}
