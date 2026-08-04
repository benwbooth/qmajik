#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x3625B (3E35:000B).
 *
 * Graphics-driver setup, display geometry selection, and allocation of the
 * reusable screen-image buffers.  This is ordinary C; the executable is the
 * authority for types, evaluation order, and control flow.
 */

typedef unsigned int word;

extern long clock(void);
extern void initgraph(int far *driver, int far *mode,
                      char far *driver_path);
extern int graphresult(void);
extern char far *grapherrormsg(int error);
extern int printf(char far *format, ...);
extern void exit(int status);
extern char far *getdrivername(void);
extern int text_different(char far *left, char far *right);
extern unsigned int read_key_code(void);
extern int initialize_graph_backing_buffers(void);
extern int load_packed_pictures(void);
extern int sprintf(char far *destination, char far *format, ...);
extern int getgraphmode(void);
extern void settextjustify(int horizontal, int vertical);
extern void setusercharsize(int left, int top, int right, int bottom);
extern void settextstyle(int font, int direction, int size);
extern void setwritemode(int mode);
extern void cleardevice(void);
extern void setcolor(int colour);
extern unsigned int imagesize(int left, int top, int right, int bottom);
extern int strcat(char far *destination, char far *source);
extern int strcpy(char far *destination, char far *source);
extern int open();
extern void setgraphmode(int mode);
extern void outtextxy(int x, int y, char far *text);
extern int getch(void);
extern void far *farmalloc(long bytes);
extern int read();
extern int close(int handle);
extern void far *malloc(unsigned int bytes);
extern void getimage(int left, int top, int right, int bottom,
                     void far *destination);
extern int textwidth(char far *text);

/*
 * Driver defaults and the character-to-image translation table precede the
 * live display state in the original data segment.  The table maps the
 * game's sparse character codes to its packed graphics-resource indices.
 */
int text_layout_marker = 60;
#define alternate_adapter_value text_layout_marker
static int graphics_error_state = 2;
unsigned int option_flash_rate = 2000U;
int option_dwell_rate = 2000;
static int graphics_reserved_option = 0;
int option_message_screen_type = 0;
int option_sound_enabled = 1;
int option_pictures_enabled = 1;
unsigned int delay_scale = 1U;
static int panel_width = 15;
static int map_width = 4;
/* The word before the style map is a flag the CGA path re-arms. */
static int graphics_flag_0022 = 1;
static unsigned char graphics_character_map[256] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
    0, 14, 15, 16, 0, 0, 0, 0, 0, 0, 0, 0, 17, 18, 19, 20,
    21, 22, 23, 0, 0, 0, 24, 0, 25, 26, 27, 28, 0, 0, 29, 0,
    0, 30, 0, 0, 0, 0, 31, 32, 33, 34, 0, 0, 35, 36, 37, 38,
    39, 0, 0, 40, 41, 0, 0, 42, 43, 44, 0, 45, 46, 0, 0, 47,
    0, 0, 48, 0, 49, 0, 0, 0, 50, 51, 0, 0, 0, 52, 53, 54,
    55, 0, 0, 0, 56, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 57, 58, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 59,
    60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 61, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 62, 0, 0, 63, 0, 0,
    0, 0, 0, 0, 64, 65, 66, 67, 68, 0, 0, 0, 69, 0, 0, 0,
    0, 0
};

void far *first_local_pointer = 0;

int viewport_left = 0;
int viewport_top = 0;
int viewport_right = 0;
int viewport_bottom = 0;
static void far *temporary_image = 0;

/* Both names denote the same work buffer in the recovered code. */
static char graphics_resource_path[2105] = {0};
#define graphics_resource_name graphics_resource_path

void far *second_local_pointer = 0;
int display_mode = 0;
#define display_kind display_mode
void far *startup_images[6] = {0};
int cell_width = 0;
int map_rows = 0;
void far *third_local_pointer = 0;
int resource_stride = 0;
static int character_pixel_width = 0;
static int display_value_0997 = 0;
static int display_value_0999 = 0;
int display_value_099b = 0;
int text_colour = 0;
static char graphics_tail_reserved_2[2] = {0};
int display_value_09a1 = 0;
int cell_height = 0;
static char graphics_tail_reserved_3[2] = {0};
static int display_value_09a7 = 0;
int panel_rows = 0;
int text_row_height = 0;
int display_value_09ad = 0;

static char graphics_driver_path[] = "..";
static char graphics_error_format[] = "graphics error: %s\n";
static char graphics_error_suffix[] =
    "You must use CGA or VGA 640x480 or EGA HIRES\n";
char first_driver_name[] = "CGA";
static char second_driver_name[] = "turn on CGA color?(y/n)\n";
static char resource_name_format[] = "%s";
char first_resource_name[] = "cga";
static char second_resource_name[] = "cgah";
static char third_driver_name[] = "EGAVGA";
char third_resource_name[] = "ega";
static char fourth_resource_name[] = "vga";
static char graphics_resource_extension[] = "terr";
static char first_resource_error[] = " graphics mode is unavailable!";
static char second_resource_error[] =
    " VGA STD (640x480), EGA HIRES and CGA only";
extern char far shared_message_buffer[];
#define external_resource_prefix shared_message_buffer
#define wipe_image (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 272U))
#define secondary_image (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 256U))
#define cursor_image (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 260U))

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
    initgraph(&graphics_driver, &graphics_mode, graphics_driver_path);
    error = graphresult();
    if (error != 0) {
        printf(graphics_error_format,
               grapherrormsg(error));
        printf(graphics_error_suffix);
        exit(1);
    }

    driver_name = getdrivername();
    comparison_name[0] = first_driver_name;
    if (text_different(driver_name, comparison_name[0]) == 0) {
        graphics_error_state = 1;
        printf(second_driver_name);
        if (read_key_code() == 0x79) {
            alternate_adapter_value = 0x23;
            setgraphmode(0);
            viewport_left = 0x11;
            viewport_right = 0x72;
            viewport_top = 10;
            viewport_bottom = 0x2c;
            display_kind = 2;
            text_row_height = 0x4e;
            map_rows = 0x23;
            cell_height = 9;
            cell_width = 9;
            initialize_graph_backing_buffers();
            sprintf(graphics_resource_path, resource_name_format,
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
            sprintf(graphics_resource_path, resource_name_format,
                    second_resource_name);
            panel_width = 1;
            map_width = 1;
        }
        graphics_flag_0022 = 1;
        load_packed_pictures();
        display_value_099b = 0;
        display_value_09a1 = 0;
        display_value_0999 = 0;
        display_value_09ad = 0;
        text_colour = 3;
        display_value_09a7 = 0;
        display_value_0997 = 0;
    }

    comparison_name[0] = third_driver_name;
    if (text_different(driver_name, comparison_name[0]) == 0) {
        display_kind = 1;
        viewport_left = 0x11;
        viewport_right = 0x30;
        viewport_top = 6;
        if ((detected_mode = getgraphmode()) == 1 ||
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
            sprintf(graphics_resource_path, resource_name_format,
                    third_resource_name);
            load_packed_pictures();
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
            sprintf(graphics_resource_path, resource_name_format,
                    fourth_resource_name);
            load_packed_pictures();
        }
        text_row_height = 0x35;
        map_rows = 0x1f;
    }

    settextjustify(0, 2);
    setusercharsize(1, 1, 1, 1);
    settextstyle(0, 0, 0);
    setusercharsize(viewport_left, viewport_right,
                    viewport_top, viewport_bottom);
    panel_rows = cell_height;
    if (display_kind != 2)
        resource_stride = cell_width / 2;
    else
        resource_stride = cell_width;

    setwritemode(0);
    cleardevice();
    setcolor(text_colour);
    image_bytes = imagesize(0, 0, cell_width, cell_height);
    sprintf(external_resource_prefix, resource_name_format,
            graphics_resource_name);
    strcat(external_resource_prefix, graphics_resource_extension);
    resource_handle = open(external_resource_prefix, 0x8004, 0x180);
    if (resource_handle == -1) {
        settextstyle(0, 0, 0);
        strcpy(external_resource_prefix, first_resource_error);
        outtextxy(1, 1, external_resource_prefix);
        strcpy(external_resource_prefix, second_resource_error);
        outtextxy(1, 2, external_resource_prefix);
        getch();
        exit(1);
    }

    for (index = 0; index < 6; ++index) {
        temporary_image = farmalloc((long)image_bytes);
        read(resource_handle, temporary_image, image_bytes);
        startup_images[index] = temporary_image;
    }
    close(resource_handle);
    wipe_image = malloc(image_bytes);

    image_bytes = imagesize(0, 0, resource_stride,
                            panel_rows / 2 + 5);
    secondary_image = malloc(image_bytes);
    getimage(1, 1, cell_width, cell_height, wipe_image);
    getimage(1, 1, resource_stride,
             panel_rows / 2 + 5, secondary_image);
    character_pixel_width = textwidth(first_driver_name + 2) + 1;
    if (display_kind == 0)
        map_rows = 0x1e;
    else if (display_kind == 2)
        map_rows = 0x23;
    else
        map_rows = 0x1f;

    final_image_bytes = imagesize(
        0, 0, cell_width * map_rows, (panel_rows / 2 + 5) * 5 - 1);
    cursor_image = farmalloc((long)final_image_bytes);
    return 0;
}
