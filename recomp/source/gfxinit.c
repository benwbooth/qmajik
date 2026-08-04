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
 * Display-setup block (DS 59A4:0000, flat 0x51940; NAMING-catalog.md
 * section 12).  Option words and the glyph remap table come first, then
 * the live display state the mode-specific setup paths below fill in.
 */
/* Characters that fit on one message line (LINE_LIMIT, 0x5194C):
   60 in the 640-pixel-wide modes, 35 in CGA colour. */
int text_layout_marker = 60;
#define message_line_limit text_layout_marker
/* PANEL_GAP (0x5194E): two by default; the CGA colour path sets one. */
static int panel_gap = 2;
unsigned int option_flash_rate = 2000U;
int option_dwell_rate = 2000;
/* Only ever holds its initial zero (0x51954). */
static int spare_option_word = 0;
/* Toggled by the O command; sits in the slot the message code reads
   as the scroll-early switch (SCROLL_EARLY, 0x51956). */
int option_message_screen_type = 0;
int option_sound_enabled = 1;
int option_pictures_enabled = 1;
/* Machine-speed class from the boot spin calibration below
   (MACHINE_PACE, 0x5195C); the sound effects divide by it. */
unsigned int delay_scale = 1U;
/* Colours for the three glyph planes (LAYER_COLOURS, 0x5195E):
   15/4/1 on EGA/VGA, 3/2/1 in CGA colour, 1/1/1 in CGA mono.
   draw_packed_glyph reaches them through glyph_plane_colors. */
static int first_plane_colour = 15;
static int second_plane_colour = 4;
static int third_plane_colour = 1;
/* Per-character remap into the packed glyph table (KIND_REMAP, 0x51964):
   256 bytes taking the game's sparse character codes to glyph indices;
   glyph.c reads it as glyph_styles. */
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

/* Mode-local wipe tile; the textinit.c layout switchers swap it with
   the game's copy at GAME_DATA+0x100 when CGA colour changes modes. */
void far *first_local_pointer = 0;

/* The box the map view is drawn in (VIEW_LEFT/TOP/RIGHT/BOTTOM,
   0x51A68..0x51A6E); also fed to setusercharsize as the scale ratio. */
int viewport_left = 0;
int viewport_top = 0;
int viewport_right = 0;
int viewport_bottom = 0;
/* Tile image being read from the tile file (LOADED_PICTURE, 0x51A70). */
static void far *loaded_picture = 0;

/* Tile-set base name ("cga"/"cgah"/"ega"/"vga"; NAME_PREFIX, 0x51A74).
   From byte five on, the same buffer holds the glyph layer table
   (LAYER_TABLE, 0x51A79): seventy kinds times three ten-byte layers,
   filled by picload.c and read through the anchor macros in glyph.c.
   Both names denote the same buffer in the recovered code. */
static char tile_set_name[2105] = {0};
#define tile_set_base tile_set_name

/* Mode-local region buffer, swapped with GAME_DATA+0x104. */
void far *second_local_pointer = 0;
/* Video class (VIDEO_CLASS, 0x522B1): 0 CGA mono, 1 EGA/VGA,
   2 CGA colour.  Zero also means "draw only the first glyph plane". */
int display_mode = 0;
#define video_class display_mode
/* Six tile images from the "...terr" file (TILE_IMAGES, 0x522B3);
   the sixth is the wall tile drawtext.c puts for character 0xdb. */
void far *startup_images[6] = {0};
int cell_width = 0;  /* pixel step across a square (STEP_ACROSS, 0x522CB) */
int map_rows = 0;    /* squares across the region (REGION_SQUARES, 0x522CD) */
/* Mode-local cell wipe image, swapped with GAME_DATA+0x110. */
void far *third_local_pointer = 0;
int resource_stride = 0; /* x where message text starts (MESSAGE_X, 0x522D3) */
/* Width of the sample "A" plus one (CHAR_WIDTH, 0x522D5). */
static int character_pixel_width = 0;
static int first_spare_colour = 0;  /* only ever cleared (0x522D7) */
static int ring_colour = 0;         /* RING_COLOUR, 0x522D9 */
int display_value_099b = 0;         /* INNER_COLOUR, 0x522DB */
int text_colour = 0;                /* TEXT/OUTER_COLOUR, 0x522DD */
static char spare_after_text_colour[2] = {0};  /* gap word, 0x522DF */
int display_value_09a1 = 0;         /* SECOND_COLOUR, 0x522E1 */
int cell_height = 0; /* pixel step down a square (STEP_DOWN, 0x522E3) */
static char spare_after_step_down[2] = {0};    /* gap word, 0x522E5 */
static int second_spare_colour = 0; /* only ever cleared (0x522E7) */
int panel_rows = 0;      /* character cell height (CHAR_HEIGHT, 0x522E9) */
int text_row_height = 0; /* RUN_LIMIT, 0x522EB */
int display_value_09ad = 0;         /* THIRD_COLOUR, 0x522ED */

static char graphics_driver_path[] = "..";
static char graphics_error_format[] = "graphics error: %s\n";
static char graphics_error_suffix[] =
    "You must use CGA or VGA 640x480 or EGA HIRES\n";
char first_driver_name[] = "CGA";
static char cga_colour_prompt[] = "turn on CGA color?(y/n)\n";
static char name_format[] = "%s";
char first_resource_name[] = "cga";
static char cga_hires_tile_set[] = "cgah";
static char egavga_driver_name[] = "EGAVGA";
char third_resource_name[] = "ega";
static char vga_tile_set[] = "vga";
static char tile_file_extension[] = "terr";
static char mode_unavailable_error[] = " graphics mode is unavailable!";
static char supported_modes_error[] =
    " VGA STD (640x480), EGA HIRES and CGA only";
extern char far shared_message_buffer[];
#define scratch_file_name shared_message_buffer
#define wipe_image (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 272U))
#define wipe_tile (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 256U))
#define region_buffer (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 260U))

/*
 * One-time display setup: time five fixed spin loops against clock()
 * to class the machine's speed, start the BGI driver, pick geometry
 * and colours for the detected adapter (CGA mono/colour or EGA/VGA),
 * load the packed pictures and the six map tiles from "<set>terr",
 * and allocate the wipe-tile, wipe-image, and region buffers.
 */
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
    int region_bytes;
    long start_time;
    long end_time;
    register unsigned spin;
    register int detected_mode;

    /* Machine-speed calibration: five identical 50000-spin loops,
       classed by elapsed clock ticks into delay_scale (MACHINE_PACE). */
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
        panel_gap = 1;
        printf(cga_colour_prompt);
        if (read_key_code() == 0x79) {  /* 'y': CGA colour, mode 0 */
            message_line_limit = 0x23;
            setgraphmode(0);
            viewport_left = 0x11;
            viewport_right = 0x72;
            viewport_top = 10;
            viewport_bottom = 0x2c;
            video_class = 2;
            text_row_height = 0x4e;
            map_rows = 0x23;
            cell_height = 9;
            cell_width = 9;
            initialize_graph_backing_buffers();
            sprintf(tile_set_name, name_format,
                    first_resource_name);
            first_plane_colour = 3;
            second_plane_colour = 2;
        } else {
            viewport_left = 0x12;
            viewport_right = 0x30;
            viewport_top = 10;
            viewport_bottom = 0x2c;
            text_row_height = 0x35;
            map_rows = 0x1e;
            cell_height = 9;
            cell_width = 0x15;
            video_class = 0;
            sprintf(tile_set_name, name_format,
                    cga_hires_tile_set);
            first_plane_colour = 1;
            second_plane_colour = 1;
        }
        third_plane_colour = 1;
        load_packed_pictures();
        display_value_099b = 0;
        display_value_09a1 = 0;
        ring_colour = 0;
        display_value_09ad = 0;
        text_colour = 3;
        second_spare_colour = 0;
        first_spare_colour = 0;
    }

    comparison_name[0] = egavga_driver_name;
    if (text_different(driver_name, comparison_name[0]) == 0) {
        video_class = 1;
        viewport_left = 0x11;
        viewport_right = 0x30;
        viewport_top = 6;
        /* The repeated mode-1 tests are the original's. */
        if ((detected_mode = getgraphmode()) == 1 ||
            detected_mode == 0 ||
            detected_mode == 1 || detected_mode == 1)
            viewport_bottom = 0x0f;
        else
            viewport_bottom = 10;

        if (detected_mode == 0) {
            display_value_099b = 0;
            display_value_09a1 = 0;
            ring_colour = 0;
            display_value_09ad = 0;
            text_colour = 1;
            second_spare_colour = 0;
            first_spare_colour = 0;
        } else if (detected_mode == 1) {
            display_value_099b = 0;
            display_value_09a1 = 0;
            ring_colour = 0;
            display_value_09ad = 0;
            text_colour = 0x0f;
            second_spare_colour = 0;
            first_spare_colour = 0;
            cell_height = 0x10;
            cell_width = 0x14;
            sprintf(tile_set_name, name_format,
                    third_resource_name);
            load_packed_pictures();
        } else {
            display_value_099b = 0;
            display_value_09a1 = 0;
            ring_colour = 0;
            display_value_09ad = 0;
            text_colour = 0x0f;
            second_spare_colour = 0;
            first_spare_colour = 0;
            cell_height = 0x17;
            cell_width = 0x14;
            sprintf(tile_set_name, name_format,
                    vga_tile_set);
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
    if (video_class != 2)
        resource_stride = cell_width / 2;
    else
        resource_stride = cell_width;

    setwritemode(0);
    cleardevice();
    setcolor(text_colour);
    image_bytes = imagesize(0, 0, cell_width, cell_height);
    sprintf(scratch_file_name, name_format,
            tile_set_base);
    strcat(scratch_file_name, tile_file_extension);
    /* Turbo C open flags: O_RDWR|O_BINARY, S_IREAD|S_IWRITE. */
    resource_handle = open(scratch_file_name, 0x8004, 0x180);
    if (resource_handle == -1) {
        settextstyle(0, 0, 0);
        strcpy(scratch_file_name, mode_unavailable_error);
        outtextxy(1, 1, scratch_file_name);
        strcpy(scratch_file_name, supported_modes_error);
        outtextxy(1, 2, scratch_file_name);
        getch();
        exit(1);
    }

    for (index = 0; index < 6; ++index) {
        loaded_picture = farmalloc((long)image_bytes);
        read(resource_handle, loaded_picture, image_bytes);
        startup_images[index] = loaded_picture;
    }
    close(resource_handle);
    wipe_image = malloc(image_bytes);

    image_bytes = imagesize(0, 0, resource_stride,
                            panel_rows / 2 + 5);
    wipe_tile = malloc(image_bytes);
    getimage(1, 1, cell_width, cell_height, wipe_image);
    getimage(1, 1, resource_stride,
             panel_rows / 2 + 5, wipe_tile);
    character_pixel_width = textwidth(first_driver_name + 2) + 1;
    if (video_class == 0)
        map_rows = 0x1e;
    else if (video_class == 2)
        map_rows = 0x23;
    else
        map_rows = 0x1f;

    region_bytes = imagesize(
        0, 0, cell_width * map_rows, (panel_rows / 2 + 5) * 5 - 1);
    region_buffer = farmalloc((long)region_bytes);
    return 0;
}
