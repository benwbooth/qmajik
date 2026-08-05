#include "qapi.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x3625B (3E35:000B).
 *
 * Graphics-driver setup, display geometry selection, and allocation of the
 * reusable screen-image buffers.  This is ordinary C; the executable is the
 * authority for types, evaluation order, and control flow.
 */

#ifndef __clang__
extern long clock(void);
#endif
#ifndef __clang__
extern void initgraph(int far *driver, int far *mode,
                      char far *driver_path);
#endif
#ifndef __clang__
extern int graphresult(void);
#endif
#ifndef __clang__
extern char far *grapherrormsg(int error);
#endif
#ifndef __clang__
extern int printf(char far *format, ...);
#endif
#ifndef __clang__
extern void exit(int status);
#endif
#ifndef __clang__
extern char far *getdrivername(void);
#endif
#ifndef __clang__
extern int text_different(char far *left, char far *right);
#endif
#ifndef __clang__
extern unsigned int read_key_code(void);
#endif
#ifndef __clang__
extern int initialize_graph_backing_buffers(void);
#endif
#ifndef __clang__
extern int load_packed_pictures(void);
#endif
#ifndef __clang__
extern int sprintf(char far *destination, char far *format, ...);
#endif
#ifndef __clang__
extern int getgraphmode(void);
#endif
#ifndef __clang__
extern void settextjustify(int horizontal, int vertical);
#endif
#ifndef __clang__
extern void setusercharsize(int left, int top, int right, int bottom);
#endif
#ifndef __clang__
extern void settextstyle(int font, int direction, int size);
#endif
#ifndef __clang__
extern void setwritemode(int mode);
#endif
#ifndef __clang__
extern void cleardevice(void);
#endif
#ifndef __clang__
extern void setcolor(int colour);
#endif
#ifndef __clang__
extern unsigned int imagesize(int left, int top, int right, int bottom);
#endif
#ifndef __clang__
extern int strcat(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern int open();
#endif
#ifndef __clang__
extern void setgraphmode(int mode);
#endif
#ifndef __clang__
extern void outtextxy(int x, int y, char far *text);
#endif
#ifndef __clang__
extern int getch(void);
#endif
#ifndef __clang__
extern void far *farmalloc(long bytes);
#endif
#ifndef __clang__
extern int read();
#endif
#ifndef __clang__
extern int close(int handle);
#endif
#ifndef __clang__
extern void far *malloc(unsigned int bytes);
#endif
#ifndef __clang__
extern void getimage(int left, int top, int right, int bottom,
                     void far *destination);
#endif
#ifndef __clang__
extern int textwidth(char far *text);
#endif

enum graphics_storage_layout {
    GRAPHICS_CHARACTER_MAP_ENTRIES = 256,
    GRAPHICS_TILE_SET_AND_LAYER_BYTES = 2105,
    GRAPHICS_TILE_IMAGE_COUNT = 6,
    GRAPHICS_CLEARED_WORD_BYTES = 2
};

enum graphics_initial_value {
    GRAPHICS_WIDE_MESSAGE_LIMIT = 60,
    GRAPHICS_DEFAULT_PANEL_GAP = 2,
    GRAPHICS_OPTION_DELAY = 2000,
    GRAPHICS_PRIMARY_PLANE_DEFAULT_COLOUR = 15,
    GRAPHICS_SECONDARY_PLANE_DEFAULT_COLOUR = 4,
    GRAPHICS_TERTIARY_PLANE_DEFAULT_COLOUR = 1
};

enum graphics_calibration_rule {
    GRAPHICS_SLOWEST_TICK_THRESHOLD = 20,
    GRAPHICS_SLOWEST_PACE_CLASS = 20,
    GRAPHICS_SLOW_TICK_THRESHOLD = 16,
    GRAPHICS_SLOW_PACE_CLASS = 17,
    GRAPHICS_MEDIUM_TICK_THRESHOLD = 12,
    GRAPHICS_MEDIUM_PACE_CLASS = 5,
    GRAPHICS_FAST_TICK_THRESHOLD = 7,
    GRAPHICS_FAST_PACE_CLASS = 3,
    GRAPHICS_FASTER_TICK_THRESHOLD = 3,
    GRAPHICS_FASTER_PACE_CLASS = 2,
    GRAPHICS_FASTEST_PACE_CLASS = 1
};

#define GRAPHICS_CALIBRATION_SPINS 50000U

enum graphics_driver_rule {
    GRAPHICS_AUTODETECT_DRIVER = 0,
    GRAPHICS_NO_ERROR = 0,
    GRAPHICS_FAILURE_EXIT_STATUS = 1,
    GRAPHICS_EXPECTED_DRIVER_COUNT = 1,
    GRAPHICS_CGA_COLOUR_REPLY = 'y',
    GRAPHICS_CGA_COLOUR_CLASS = 2,
    GRAPHICS_CGA_MONO_CLASS = 0,
    GRAPHICS_EGA_VGA_CLASS = 1,
    GRAPHICS_CGA_COLOUR_MODE = 0,
    GRAPHICS_EGA_STANDARD_MODE = 0,
    GRAPHICS_EGA_HIRES_MODE = 1
};

enum graphics_display_geometry {
    GRAPHICS_CGA_COLOUR_MESSAGE_LIMIT = 35,
    GRAPHICS_CGA_COLOUR_FRAME_LEFT = 17,
    GRAPHICS_CGA_COLOUR_FRAME_RIGHT = 114,
    GRAPHICS_CGA_FRAME_TOP = 10,
    GRAPHICS_CGA_FRAME_BOTTOM = 44,
    GRAPHICS_CGA_COLOUR_RUN_LIMIT = 78,
    GRAPHICS_CGA_COLOUR_REGION_SQUARES = 35,
    GRAPHICS_CGA_CELL_PIXELS = 9,
    GRAPHICS_CGA_MONO_FRAME_LEFT = 18,
    GRAPHICS_CGA_MONO_FRAME_RIGHT = 48,
    GRAPHICS_CGA_MONO_RUN_LIMIT = 53,
    GRAPHICS_CGA_MONO_REGION_SQUARES = 30,
    GRAPHICS_CGA_MONO_STEP_ACROSS = 21,
    GRAPHICS_EGA_VGA_FRAME_LEFT = 17,
    GRAPHICS_EGA_VGA_FRAME_RIGHT = 48,
    GRAPHICS_EGA_VGA_FRAME_TOP = 6,
    GRAPHICS_EGA_STANDARD_FRAME_BOTTOM = 15,
    GRAPHICS_EGA_VGA_OTHER_FRAME_BOTTOM = 10,
    GRAPHICS_EGA_STEP_DOWN = 16,
    GRAPHICS_VGA_STEP_DOWN = 23,
    GRAPHICS_EGA_VGA_STEP_ACROSS = 20,
    GRAPHICS_EGA_VGA_RUN_LIMIT = 53,
    GRAPHICS_EGA_VGA_REGION_SQUARES = 31
};

enum graphics_colour_rule {
    GRAPHICS_BLACK = 0,
    GRAPHICS_CGA_COLOUR_TEXT = 3,
    GRAPHICS_CGA_PRIMARY_PLANE = 3,
    GRAPHICS_CGA_SECONDARY_PLANE = 2,
    GRAPHICS_MONO_PLANE = 1,
    GRAPHICS_EGA_STANDARD_TEXT = 1,
    GRAPHICS_EGA_VGA_TEXT = 15
};

enum graphics_text_rule {
    GRAPHICS_TEXT_LEFT = 0,
    GRAPHICS_TEXT_CENTRED = 2,
    GRAPHICS_SCALE_UNIT = 1,
    GRAPHICS_DEFAULT_FONT = 0,
    GRAPHICS_HORIZONTAL_TEXT = 0,
    GRAPHICS_DEFAULT_TEXT_SIZE = 0,
    GRAPHICS_COPY_WRITE_MODE = 0,
    GRAPHICS_MESSAGE_WIDTH_DIVISOR = 2
};

enum graphics_image_rule {
    GRAPHICS_IMAGE_ORIGIN = 0,
    GRAPHICS_IMAGE_INSET = 1,
    GRAPHICS_MESSAGE_TOP_PADDING = 5,
    GRAPHICS_MESSAGE_LINE_COUNT = 5,
    GRAPHICS_REGION_BOTTOM_ADJUSTMENT = 1,
    GRAPHICS_WIDTH_SAMPLE_OFFSET = 2,
    GRAPHICS_INVALID_FILE_HANDLE = -1
};

/*
 * Display-setup block (DS 59A4:0000, flat 0x51940; NAMING-catalog.md
 * section 12).  Option words and the glyph remap table come first, then
 * the live display state the mode-specific setup paths below fill in.
 */
/* Characters that fit on one message line (LINE_LIMIT, 0x5194C):
   60 in the 640-pixel-wide modes, 35 in CGA colour. */
int message_line_limit = GRAPHICS_WIDE_MESSAGE_LIMIT;
/* PANEL_GAP (0x5194E): two by default; the CGA colour path sets one. */
static int panel_gap = GRAPHICS_DEFAULT_PANEL_GAP;
unsigned int option_flash_rate = GRAPHICS_OPTION_DELAY;
int option_dwell_rate = GRAPHICS_OPTION_DELAY;
/* Only ever holds its initial zero (0x51954). */
static int option_reserved_zero = 0;
/* Toggled by the O command; sits in the slot the message code reads
   as the scroll-early switch (SCROLL_EARLY, 0x51956). */
int option_scroll_early = 0;
int option_sound_enabled = 1;
int option_pictures_enabled = 1;
/* Machine-speed class from the boot spin calibration below
   (MACHINE_PACE, 0x5195C); the sound effects divide by it. */
unsigned int machine_pace = 1U;
/* Colours for the three glyph planes (LAYER_COLOURS, 0x5195E):
   15/4/1 on EGA/VGA, 3/2/1 in CGA colour, 1/1/1 in CGA mono.
   draw_packed_glyph reaches them through glyph_plane_colors. */
static int glyph_primary_plane_colour =
    GRAPHICS_PRIMARY_PLANE_DEFAULT_COLOUR;
static int glyph_secondary_plane_colour =
    GRAPHICS_SECONDARY_PLANE_DEFAULT_COLOUR;
static int glyph_tertiary_plane_colour =
    GRAPHICS_TERTIARY_PLANE_DEFAULT_COLOUR;
/* Per-character remap into the packed glyph table (KIND_REMAP, 0x51964):
   256 bytes taking the game's sparse character codes to glyph indices;
   glyph.c reads it as glyph_kind_remap. */
static unsigned char graphics_character_map[GRAPHICS_CHARACTER_MAP_ENTRIES] = {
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
void far *mode_run_image = 0;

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
static char tile_set_name[GRAPHICS_TILE_SET_AND_LAYER_BYTES] = {0};
#define tile_set_base tile_set_name

/* Mode-local region buffer, swapped with GAME_DATA+0x104. */
void far *mode_region_image = 0;
/* Video class (VIDEO_CLASS, 0x522B1): 0 CGA mono, 1 EGA/VGA,
   2 CGA colour.  Zero also means "draw only the first glyph plane". */
int video_class = 0;
/* Six tile images from the "...terr" file (TILE_IMAGES, 0x522B3);
   the sixth is the wall tile drawtext.c puts for character 0xdb. */
void far *tile_images[GRAPHICS_TILE_IMAGE_COUNT] = {0};
int step_across = 0;  /* pixel step across a square (STEP_ACROSS, 0x522CB) */
int region_squares = 0;    /* squares across the region (REGION_SQUARES, 0x522CD) */
/* Mode-local cell wipe image, swapped with GAME_DATA+0x110. */
void far *mode_cell_wipe_image = 0;
int message_x = 0; /* x where message text starts (MESSAGE_X, 0x522D3) */
/* Width of the sample "A" plus one (CHAR_WIDTH, 0x522D5). */
static int character_pixel_width = 0;
static int cleared_colour_word_one = 0; /* only ever cleared (0x522D7) */
static int effect_glyph_colour = 0;         /* RING_COLOUR, 0x522D9 */
int deep_border_colour = 0;         /* INNER_COLOUR, 0x522DB */
int text_colour = 0;                /* TEXT/OUTER_COLOUR, 0x522DD */
static char cleared_word_after_text_colour[GRAPHICS_CLEARED_WORD_BYTES] = {0}; /* gap word, 0x522DF */
int inner_border_colour = 0;         /* SECOND_COLOUR, 0x522E1 */
int step_down = 0; /* pixel step down a square (STEP_DOWN, 0x522E3) */
static char cleared_word_after_step_down[GRAPHICS_CLEARED_WORD_BYTES] = {0}; /* gap word, 0x522E5 */
static int cleared_colour_word_two = 0; /* only ever cleared (0x522E7) */
int char_height = 0;      /* character cell height (CHAR_HEIGHT, 0x522E9) */
int run_limit = 0; /* RUN_LIMIT, 0x522EB */
int accent_border_colour = 0;         /* THIRD_COLOUR, 0x522ED */

static char graphics_driver_path[] = "..";
static char graphics_error_format[] = "graphics error: %s\n";
static char graphics_error_suffix[] =
    "You must use CGA or VGA 640x480 or EGA HIRES\n";
char cga_driver_name[] = "CGA";
static char cga_colour_prompt[] = "turn on CGA color?(y/n)\n";
static char name_format[] = "%s";
char cga_tile_set[] = "cga";
static char cga_hires_tile_set[] = "cgah";
static char egavga_driver_name[] = "EGAVGA";
char ega_tile_set[] = "ega";
static char vga_tile_set[] = "vga";
static char tile_file_extension[] = "terr";
static char mode_unavailable_error[] = " graphics mode is unavailable!";
static char supported_modes_error[] =
    " VGA STD (640x480), EGA HIRES and CGA only";
extern char far shared_message_buffer[];
#define tile_resource_path shared_message_buffer
#define shared_wipe_image (shared_game_state.view_wipe_image)
#define shared_run_image (shared_game_state.view_run_image)
#define shared_region_buffer (shared_game_state.view_region_buffer)

/*
 * One-time display setup: time five fixed spin loops against clock()
 * to class the machine's speed, start the BGI driver, pick geometry
 * and colours for the detected adapter (CGA mono/colour or EGA/VGA),
 * load the packed pictures and the six map tiles from "<set>terr",
 * and allocate the wipe-tile, wipe-image, and region buffers.
 */
int initialize_graphics_resources(void)
{
    int tile_file_handle;
    int tile_index;
    char far *driver_name;
    int graphics_error;
    int graphics_driver;
    int graphics_mode;
    char far *expected_driver_name[GRAPHICS_EXPECTED_DRIVER_COUNT];
    int image_buffer_bytes;
    int region_bytes;
    long start_time;
    long end_time;
    register unsigned calibration_ticks;
    register int detected_mode;

    /* Machine-speed calibration: five identical 50000-spin loops,
       classed by elapsed clock ticks into machine_pace (MACHINE_PACE). */
    start_time = clock();
    for (calibration_ticks = 0;
         calibration_ticks < GRAPHICS_CALIBRATION_SPINS;
         ++calibration_ticks)
        ;
    for (calibration_ticks = 0;
         calibration_ticks < GRAPHICS_CALIBRATION_SPINS;
         ++calibration_ticks)
        ;
    for (calibration_ticks = 0;
         calibration_ticks < GRAPHICS_CALIBRATION_SPINS;
         ++calibration_ticks)
        ;
    for (calibration_ticks = 0;
         calibration_ticks < GRAPHICS_CALIBRATION_SPINS;
         ++calibration_ticks)
        ;
    for (calibration_ticks = 0;
         calibration_ticks < GRAPHICS_CALIBRATION_SPINS;
         ++calibration_ticks)
        ;
    end_time = clock();

    calibration_ticks = (unsigned)(end_time - start_time);
    if (calibration_ticks >= GRAPHICS_SLOWEST_TICK_THRESHOLD)
        machine_pace = GRAPHICS_SLOWEST_PACE_CLASS;
    else if (calibration_ticks >= GRAPHICS_SLOW_TICK_THRESHOLD)
        machine_pace = GRAPHICS_SLOW_PACE_CLASS;
    else if (calibration_ticks >= GRAPHICS_MEDIUM_TICK_THRESHOLD)
        machine_pace = GRAPHICS_MEDIUM_PACE_CLASS;
    else if (calibration_ticks >= GRAPHICS_FAST_TICK_THRESHOLD)
        machine_pace = GRAPHICS_FAST_PACE_CLASS;
    else if (calibration_ticks >= GRAPHICS_FASTER_TICK_THRESHOLD)
        machine_pace = GRAPHICS_FASTER_PACE_CLASS;
    else
        machine_pace = GRAPHICS_FASTEST_PACE_CLASS;

    graphics_driver = GRAPHICS_AUTODETECT_DRIVER;
    initgraph(&graphics_driver, &graphics_mode, graphics_driver_path);
    graphics_error = graphresult();
    if (graphics_error != GRAPHICS_NO_ERROR) {
        printf(graphics_error_format,
               grapherrormsg(graphics_error));
        printf(graphics_error_suffix);
        exit(GRAPHICS_FAILURE_EXIT_STATUS);
    }

    driver_name = getdrivername();
    expected_driver_name[0] = cga_driver_name;
    if (text_different(driver_name, expected_driver_name[0]) == 0) {
        panel_gap = GRAPHICS_SCALE_UNIT;
        printf(cga_colour_prompt);
        if (read_key_code() == GRAPHICS_CGA_COLOUR_REPLY) {
            message_line_limit = GRAPHICS_CGA_COLOUR_MESSAGE_LIMIT;
            setgraphmode(GRAPHICS_CGA_COLOUR_MODE);
            viewport_left = GRAPHICS_CGA_COLOUR_FRAME_LEFT;
            viewport_right = GRAPHICS_CGA_COLOUR_FRAME_RIGHT;
            viewport_top = GRAPHICS_CGA_FRAME_TOP;
            viewport_bottom = GRAPHICS_CGA_FRAME_BOTTOM;
            video_class = GRAPHICS_CGA_COLOUR_CLASS;
            run_limit = GRAPHICS_CGA_COLOUR_RUN_LIMIT;
            region_squares = GRAPHICS_CGA_COLOUR_REGION_SQUARES;
            step_down = GRAPHICS_CGA_CELL_PIXELS;
            step_across = GRAPHICS_CGA_CELL_PIXELS;
            initialize_graph_backing_buffers();
            sprintf(tile_set_name, name_format,
                    cga_tile_set);
            glyph_primary_plane_colour = GRAPHICS_CGA_PRIMARY_PLANE;
            glyph_secondary_plane_colour = GRAPHICS_CGA_SECONDARY_PLANE;
        } else {
            viewport_left = GRAPHICS_CGA_MONO_FRAME_LEFT;
            viewport_right = GRAPHICS_CGA_MONO_FRAME_RIGHT;
            viewport_top = GRAPHICS_CGA_FRAME_TOP;
            viewport_bottom = GRAPHICS_CGA_FRAME_BOTTOM;
            run_limit = GRAPHICS_CGA_MONO_RUN_LIMIT;
            region_squares = GRAPHICS_CGA_MONO_REGION_SQUARES;
            step_down = GRAPHICS_CGA_CELL_PIXELS;
            step_across = GRAPHICS_CGA_MONO_STEP_ACROSS;
            video_class = GRAPHICS_CGA_MONO_CLASS;
            sprintf(tile_set_name, name_format,
                    cga_hires_tile_set);
            glyph_primary_plane_colour = GRAPHICS_MONO_PLANE;
            glyph_secondary_plane_colour = GRAPHICS_MONO_PLANE;
        }
        glyph_tertiary_plane_colour = GRAPHICS_MONO_PLANE;
        load_packed_pictures();
        deep_border_colour = 0;
        inner_border_colour = 0;
        effect_glyph_colour = 0;
        accent_border_colour = 0;
        text_colour = GRAPHICS_CGA_COLOUR_TEXT;
        cleared_colour_word_two = 0;
        cleared_colour_word_one = 0;
    }

    expected_driver_name[0] = egavga_driver_name;
    if (text_different(driver_name, expected_driver_name[0]) == 0) {
        video_class = GRAPHICS_EGA_VGA_CLASS;
        viewport_left = GRAPHICS_EGA_VGA_FRAME_LEFT;
        viewport_right = GRAPHICS_EGA_VGA_FRAME_RIGHT;
        viewport_top = GRAPHICS_EGA_VGA_FRAME_TOP;
        /* The repeated mode-1 tests are the original's. */
        if ((detected_mode = getgraphmode()) == GRAPHICS_EGA_HIRES_MODE ||
            detected_mode == GRAPHICS_EGA_STANDARD_MODE ||
            detected_mode == GRAPHICS_EGA_HIRES_MODE ||
            detected_mode == GRAPHICS_EGA_HIRES_MODE)
            viewport_bottom = GRAPHICS_EGA_STANDARD_FRAME_BOTTOM;
        else
            viewport_bottom = GRAPHICS_EGA_VGA_OTHER_FRAME_BOTTOM;

        if (detected_mode == GRAPHICS_EGA_STANDARD_MODE) {
            deep_border_colour = 0;
            inner_border_colour = 0;
            effect_glyph_colour = 0;
            accent_border_colour = 0;
            text_colour = GRAPHICS_EGA_STANDARD_TEXT;
            cleared_colour_word_two = 0;
            cleared_colour_word_one = 0;
        } else if (detected_mode == GRAPHICS_EGA_HIRES_MODE) {
            deep_border_colour = 0;
            inner_border_colour = 0;
            effect_glyph_colour = 0;
            accent_border_colour = 0;
            text_colour = GRAPHICS_EGA_VGA_TEXT;
            cleared_colour_word_two = 0;
            cleared_colour_word_one = 0;
            step_down = GRAPHICS_EGA_STEP_DOWN;
            step_across = GRAPHICS_EGA_VGA_STEP_ACROSS;
            sprintf(tile_set_name, name_format,
                    ega_tile_set);
            load_packed_pictures();
        } else {
            deep_border_colour = 0;
            inner_border_colour = 0;
            effect_glyph_colour = 0;
            accent_border_colour = 0;
            text_colour = GRAPHICS_EGA_VGA_TEXT;
            cleared_colour_word_two = 0;
            cleared_colour_word_one = 0;
            step_down = GRAPHICS_VGA_STEP_DOWN;
            step_across = GRAPHICS_EGA_VGA_STEP_ACROSS;
            sprintf(tile_set_name, name_format,
                    vga_tile_set);
            load_packed_pictures();
        }
        run_limit = GRAPHICS_EGA_VGA_RUN_LIMIT;
        region_squares = GRAPHICS_EGA_VGA_REGION_SQUARES;
    }

    settextjustify(GRAPHICS_TEXT_LEFT, GRAPHICS_TEXT_CENTRED);
    setusercharsize(GRAPHICS_SCALE_UNIT, GRAPHICS_SCALE_UNIT,
                    GRAPHICS_SCALE_UNIT, GRAPHICS_SCALE_UNIT);
    settextstyle(GRAPHICS_DEFAULT_FONT, GRAPHICS_HORIZONTAL_TEXT,
                 GRAPHICS_DEFAULT_TEXT_SIZE);
    setusercharsize(viewport_left, viewport_right,
                    viewport_top, viewport_bottom);
    char_height = step_down;
    if (video_class != GRAPHICS_CGA_COLOUR_CLASS)
        message_x = step_across / GRAPHICS_MESSAGE_WIDTH_DIVISOR;
    else
        message_x = step_across;

    setwritemode(GRAPHICS_COPY_WRITE_MODE);
    cleardevice();
    setcolor(text_colour);
    image_buffer_bytes = imagesize(GRAPHICS_IMAGE_ORIGIN,
                                   GRAPHICS_IMAGE_ORIGIN,
                                   step_across, step_down);
    sprintf(tile_resource_path, name_format,
            tile_set_base);
    strcat(tile_resource_path, tile_file_extension);
    /* Turbo C open flags: O_RDWR|O_BINARY, S_IREAD|S_IWRITE. */
    tile_file_handle = open(tile_resource_path,
                            QMAJIK_OPEN_BINARY_READ_WRITE,
                            QMAJIK_FILE_READ_WRITE_PERMISSIONS);
    if (tile_file_handle == GRAPHICS_INVALID_FILE_HANDLE) {
        settextstyle(GRAPHICS_DEFAULT_FONT, GRAPHICS_HORIZONTAL_TEXT,
                     GRAPHICS_DEFAULT_TEXT_SIZE);
        strcpy(tile_resource_path, mode_unavailable_error);
        outtextxy(GRAPHICS_IMAGE_INSET, GRAPHICS_IMAGE_INSET,
                  tile_resource_path);
        strcpy(tile_resource_path, supported_modes_error);
        outtextxy(GRAPHICS_IMAGE_INSET, GRAPHICS_TEXT_CENTRED,
                  tile_resource_path);
        getch();
        exit(GRAPHICS_FAILURE_EXIT_STATUS);
    }

    for (tile_index = 0;
         tile_index < GRAPHICS_TILE_IMAGE_COUNT;
         ++tile_index) {
        loaded_picture = farmalloc((long)image_buffer_bytes);
        read(tile_file_handle, loaded_picture, image_buffer_bytes);
        tile_images[tile_index] = loaded_picture;
    }
    close(tile_file_handle);
    shared_wipe_image = malloc(image_buffer_bytes);

    image_buffer_bytes = imagesize(
        GRAPHICS_IMAGE_ORIGIN, GRAPHICS_IMAGE_ORIGIN, message_x,
        char_height / GRAPHICS_MESSAGE_WIDTH_DIVISOR +
            GRAPHICS_MESSAGE_TOP_PADDING);
    shared_run_image = malloc(image_buffer_bytes);
    getimage(GRAPHICS_IMAGE_INSET, GRAPHICS_IMAGE_INSET,
             step_across, step_down, shared_wipe_image);
    getimage(GRAPHICS_IMAGE_INSET, GRAPHICS_IMAGE_INSET, message_x,
             char_height / GRAPHICS_MESSAGE_WIDTH_DIVISOR +
                 GRAPHICS_MESSAGE_TOP_PADDING,
             shared_run_image);
    character_pixel_width =
        textwidth(cga_driver_name + GRAPHICS_WIDTH_SAMPLE_OFFSET) + 1;
    if (video_class == GRAPHICS_CGA_MONO_CLASS)
        region_squares = GRAPHICS_CGA_MONO_REGION_SQUARES;
    else if (video_class == GRAPHICS_CGA_COLOUR_CLASS)
        region_squares = GRAPHICS_CGA_COLOUR_REGION_SQUARES;
    else
        region_squares = GRAPHICS_EGA_VGA_REGION_SQUARES;

    region_bytes = imagesize(
        GRAPHICS_IMAGE_ORIGIN, GRAPHICS_IMAGE_ORIGIN,
        step_across * region_squares,
        (char_height / GRAPHICS_MESSAGE_WIDTH_DIVISOR +
         GRAPHICS_MESSAGE_TOP_PADDING) * GRAPHICS_MESSAGE_LINE_COUNT -
            GRAPHICS_REGION_BOTTOM_ADJUSTMENT);
    shared_region_buffer = farmalloc((long)region_bytes);
    return 0;
}
