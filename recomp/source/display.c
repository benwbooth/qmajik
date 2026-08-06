#define QMAJIK_TURBO_CALL_HEADER "dspcall.h"
#include "qconst.h"
/* Display initialization, text, graphics buffers, and glyphs (C3625). */

/* ===== Begin inlined source: gfxinit.c ===== */
#include "qapi.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x3625B (3E35:000B).
 *
 * Graphics-driver setup, display geometry selection, and allocation of the
 * reusable screen-image buffers.  This is ordinary C; the executable is the
 * authority for types, evaluation order, and control flow.
 */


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
int glyph_primary_plane_colour =
    GRAPHICS_PRIMARY_PLANE_DEFAULT_COLOUR;
int glyph_secondary_plane_colour =
    GRAPHICS_SECONDARY_PLANE_DEFAULT_COLOUR;
int glyph_tertiary_plane_colour =
    GRAPHICS_TERTIARY_PLANE_DEFAULT_COLOUR;
/* Per-character remap into the packed glyph table (KIND_REMAP, 0x51964):
   256 bytes taking the game's sparse character codes to glyph indices;
   glyph.c reads it as glyph_kind_remap. */
unsigned char graphics_character_map[GRAPHICS_CHARACTER_MAP_ENTRIES] = {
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
char tile_set_name[GRAPHICS_TILE_SET_AND_LAYER_BYTES] = {0};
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
char picture_name_format[] = "%s";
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
            sprintf(tile_set_name, picture_name_format,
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
            sprintf(tile_set_name, picture_name_format,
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
            sprintf(tile_set_name, picture_name_format,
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
            sprintf(tile_set_name, picture_name_format,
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
    sprintf(tile_resource_path, picture_name_format,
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
/* ===== End inlined source: gfxinit.c ===== */
/* ===== Begin inlined source: textall.c ===== */
#include "qconst.h"
/* Original splash, text, title, sound, and layout translation unit. */


/* ===== Begin inlined source: splash.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Splash-screen artwork dispatcher recovered from MAJIK.EXE. */

enum splash_picture {
    SPLASH_TITLE_PICTURE = 0,
    SPLASH_ILLUSTRATION_FOUR_PICTURE = 1,
    SPLASH_DEATH_PICTURE = 2,
    SPLASH_BACKGROUND_PICTURE = 3,
    SPLASH_ILLUSTRATION_ZERO_PICTURE = 4
};

enum splash_display_class {
    SPLASH_PLANAR_DISPLAY = 1,
    SPLASH_CGA_DISPLAY = 2,
    SPLASH_GRAPH_MODE_ZERO = 0,
    SPLASH_GRAPH_MODE_ONE = 1
};

enum splash_resource_style {
    SPLASH_STANDARD_STYLE = 1,
    SPLASH_CGA_DRAGON_STYLE = 2,
    SPLASH_CGA_LOGO_STYLE = 3,
    SPLASH_PLANAR_DRAGON_STYLE = 4,
    SPLASH_FULL_PALETTE_STYLE = 15
};

enum splash_placement {
    SPLASH_HERCULES_LEFT_X = 150,
    SPLASH_HERCULES_LEFT_Y = 10,
    SPLASH_HERCULES_RIGHT_X = 389,
    SPLASH_HERCULES_LOGO_X = 140,
    SPLASH_HERCULES_LOGO_Y = 242,
    SPLASH_PLANAR_LEFT_X = 130,
    SPLASH_PLANAR_LEFT_Y = 30,
    SPLASH_PLANAR_RIGHT_X = 369,
    SPLASH_PLANAR_RIGHT_Y = 20,
    SPLASH_PLANAR_CGA_LOGO_X = 170,
    SPLASH_PLANAR_CGA_LOGO_Y = 270,
    SPLASH_PLANAR_LOGO_X = 120,
    SPLASH_PLANAR_LOGO_Y = 300,
    SPLASH_CGA_DRAGON_X = 35,
    SPLASH_CGA_LOGO_X = 30,
    SPLASH_CGA_LOGO_Y = 134,
    SPLASH_BORDERED_CGA_DRAGON_X = 50,
    SPLASH_BORDERED_CGA_DRAGON_Y = 25,
    SPLASH_BORDERED_CGA_LOGO_X = 325,
    SPLASH_BORDERED_CGA_LOGO_Y = 50,
    SPLASH_PLANAR_ART_X = 215,
    SPLASH_CGA_ART_X = 220,
    SPLASH_ILLUSTRATION_FOUR_Y = 38,
    SPLASH_CGA_ILLUSTRATION_FOUR_X = 221,
    SPLASH_CGA_ILLUSTRATION_FOUR_Y = 25,
    SPLASH_DEATH_Y = 23,
    SPLASH_CGA_DEATH_Y = 10,
    SPLASH_BACKGROUND_Y = 20,
    SPLASH_CGA_BACKGROUND_Y = 10,
    SPLASH_ILLUSTRATION_ZERO_Y = 20,
    SPLASH_CGA_ILLUSTRATION_ZERO_Y = 4
};

extern int near option_pictures_enabled;
extern int near video_class;
#define splash_graphics_ready option_pictures_enabled
#define splash_display_type video_class

/* This historical call shape is the ABI-compatible picture-loader entry. */

char splash_hercules[] = "HERC";
char splash_dragon_left[] = "drag1";
char splash_dragon_right[] = "drag2";
char splash_logo[] = "majlogo";
char splash_cga_logo[] = "mlogocga";
char splash_cga_dragon[] = "drag1cga";
char splash_illustration_four[] = "ill4";
char splash_cga_illustration_four[] = "ill4cga";
char splash_death[] = "deth";
char splash_cga_death[] = "dethcga";
char splash_background[] = "mbackc";
char splash_cga_background[] = "mbackcga";
char splash_illustration_zero[] = "ill0";
char splash_cga_illustration_zero[] = "ill0cga";

/*
 * Draw one of the five full-screen pictures when pictures are on:
 * 0 the title (the two dragon halves, sound effect 7, and the logo),
 * 1 illustration "ill4", 2 the death picture "deth", 3 the background
 * "mbackc", 4 illustration "ill0".  Each case picks the resource
 * variant and placement for the current video class; the Hercules
 * driver gets its own title placement.
 */
int show_splash_art(int picture)
{
    register int graph_mode;

    if (splash_graphics_ready == 0)
        return 0;
    switch (picture) {
    case SPLASH_TITLE_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY) {
            if (text_different(getdrivername(), splash_hercules) == 0) {
                load_reaction_resource(
                    splash_dragon_left, SPLASH_HERCULES_LEFT_X,
                    SPLASH_HERCULES_LEFT_Y, SPLASH_STANDARD_STYLE, 0);
                load_reaction_resource(
                    splash_dragon_right, SPLASH_HERCULES_RIGHT_X, 0,
                    SPLASH_STANDARD_STYLE, 0);
                play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
                load_reaction_resource(
                    splash_logo, SPLASH_HERCULES_LOGO_X,
                    SPLASH_HERCULES_LOGO_Y, SPLASH_STANDARD_STYLE, 0);
            } else {
                if ((graph_mode = getgraphmode()) == SPLASH_GRAPH_MODE_ONE ||
                    graph_mode == SPLASH_GRAPH_MODE_ONE ||
                    graph_mode == SPLASH_GRAPH_MODE_ZERO ||
                    graph_mode == SPLASH_GRAPH_MODE_ONE) {
                    load_reaction_resource(
                        splash_dragon_left, SPLASH_PLANAR_LEFT_X,
                        SPLASH_PLANAR_LEFT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    load_reaction_resource(
                        splash_dragon_right, SPLASH_PLANAR_RIGHT_X,
                        SPLASH_PLANAR_RIGHT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
                    load_reaction_resource(
                        splash_cga_logo, SPLASH_PLANAR_CGA_LOGO_X,
                        SPLASH_PLANAR_CGA_LOGO_Y,
                        SPLASH_FULL_PALETTE_STYLE, 0);
                } else {
                    draw_layered_viewport_border();
                    load_reaction_resource(
                        splash_dragon_left, SPLASH_PLANAR_LEFT_X,
                        SPLASH_PLANAR_LEFT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    load_reaction_resource(
                        splash_dragon_right, SPLASH_PLANAR_RIGHT_X,
                        SPLASH_PLANAR_RIGHT_Y, SPLASH_PLANAR_DRAGON_STYLE, 0);
                    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
                    load_reaction_resource(
                        splash_logo, SPLASH_PLANAR_LOGO_X,
                        SPLASH_PLANAR_LOGO_Y, SPLASH_FULL_PALETTE_STYLE, 0);
                }
            }
        } else if (splash_display_type == SPLASH_CGA_DISPLAY) {
            load_reaction_resource(
                splash_cga_dragon, SPLASH_CGA_DRAGON_X, 0,
                SPLASH_CGA_DRAGON_STYLE, 0);
            play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
            load_reaction_resource(
                splash_cga_logo, SPLASH_CGA_LOGO_X, SPLASH_CGA_LOGO_Y,
                SPLASH_CGA_LOGO_STYLE, 0);
        } else {
            draw_layered_viewport_border();
            load_reaction_resource(
                splash_cga_dragon, SPLASH_BORDERED_CGA_DRAGON_X,
                SPLASH_BORDERED_CGA_DRAGON_Y, SPLASH_STANDARD_STYLE, 0);
            play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
            load_reaction_resource(
                splash_cga_logo, SPLASH_BORDERED_CGA_LOGO_X,
                SPLASH_BORDERED_CGA_LOGO_Y, SPLASH_STANDARD_STYLE, 0);
        }
        break;
    case SPLASH_ILLUSTRATION_FOUR_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_illustration_four, SPLASH_PLANAR_ART_X,
                SPLASH_ILLUSTRATION_FOUR_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_illustration_four,
                SPLASH_CGA_ILLUSTRATION_FOUR_X,
                SPLASH_CGA_ILLUSTRATION_FOUR_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    case SPLASH_DEATH_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_death, SPLASH_PLANAR_ART_X, SPLASH_DEATH_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_death, SPLASH_CGA_ART_X, SPLASH_CGA_DEATH_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    case SPLASH_BACKGROUND_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_background, SPLASH_PLANAR_ART_X,
                SPLASH_BACKGROUND_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_background, SPLASH_CGA_ART_X,
                SPLASH_CGA_BACKGROUND_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    case SPLASH_ILLUSTRATION_ZERO_PICTURE:
        if (splash_display_type == SPLASH_PLANAR_DISPLAY)
            load_reaction_resource(
                splash_illustration_zero, SPLASH_PLANAR_ART_X,
                SPLASH_ILLUSTRATION_ZERO_Y, SPLASH_FULL_PALETTE_STYLE, 0);
        else
            load_reaction_resource(
                splash_cga_illustration_zero, SPLASH_CGA_ART_X,
                SPLASH_CGA_ILLUSTRATION_ZERO_Y,
                SPLASH_FULL_PALETTE_STYLE, 0);
        break;
    }
    return 0;
}
/* ===== End inlined source: splash.c ===== */
/* ===== Begin inlined source: reactld.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Reaction-message resource loading recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];

char reaction_format[] = "%s.";
extern char near splash_hercules[];
extern char near cga_tile_set[];
extern char near ega_tile_set[];
extern int near video_class;
#define hercules_driver_name splash_hercules
char hercules_extension[] = "hrc";
#define reaction_second ega_tile_set
#define reaction_third cga_tile_set
char cga_mono_extension[] = "cgb";
#define reaction_message_variant video_class

/*
 * Load the full-screen picture "<name>.<ext>" for the current video
 * class ("hrc" or "ega" on class 1 by driver, "cga" on class 2,
 * "cgb" on class 0) and put it on screen.  The style and mode select
 * the historical resource-loader entry but are not used after selection.
 */
int load_reaction_resource(char far *name, int x, int y,
                           int unused_style, int unused_mode)
{
    void far *data;
    register int handle;
    register unsigned int size;

    sprintf(shared_message_buffer, reaction_format, name);
    if (reaction_message_variant == 1) {
        if (!text_different(getdrivername(), hercules_driver_name))
            strcat(shared_message_buffer, hercules_extension);
        else
            strcat(shared_message_buffer, reaction_second);
    } else if (reaction_message_variant == 2) {
        strcat(shared_message_buffer, reaction_third);
    } else {
        strcat(shared_message_buffer, cga_mono_extension);
    }

    if ((handle = open(
             shared_message_buffer, QMAJIK_OPEN_BINARY_READ_WRITE)) != -1) {
        size = filelength(handle);
        if ((data = farmalloc((unsigned long)size)) != 0) {
            read(handle, data, size);
            putimage(x, y, data, 0);
            close(handle);
            farfree(data);
        }
    }
    return 0;
}
/* ===== End inlined source: reactld.c ===== */
/* ===== Begin inlined source: options.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "qconst.h"
/* Game-options command. Recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
enum option_data_offset {
    OPTION_DEFAULT_SPELLCAST_OFFSET = 0
};
/* The option word at the head of the cast-command block (command_message_data,
   flat 0x4BA10). */
#define default_spellcast_option \
    QMAJIK_COMMAND_WORD(OPTION_DEFAULT_SPELLCAST_OFFSET)

extern unsigned int near option_flash_rate;
extern int near option_dwell_rate;
extern int near option_scroll_early;
extern int near option_sound_enabled;
extern int near option_pictures_enabled;

static char option_message_prompt[] =
    "toggle message screen type? (y/n)";
static char option_flash_prompt[] = "set flashrate? (y/n)";
static char option_flash_format[] = "flashrate is %u";
static char option_flash_keys[] =
    "upkey for slower, downkey for faster flash <esc>";
static char option_dwell_prompt[] = "set dwellrate? (y/n)";
static char option_dwell_format[] = "dwellrate is %u";
static char option_dwell_keys[] =
    "upkey for longer, downkey for shorter dwell <esc>";
static char option_spell_off[] = "default spellcast level is OFF";
static char option_spell_on[] = "default spellcast level is ON";
static char option_spell_prompt[] = "toggle spellcast option? (y/n)";
static char option_sound_on[] = "Sound is ON. ";
static char option_sound_off[] = "Sound is OFF. ";
static char option_sound_prompt[] = "Toggle Sound? (y/n)";
static char option_pictures_on[] = "Pictures are ON. ";
static char option_pictures_off[] = "Pictures are OFF. ";
static char option_pictures_prompt[] = "Toggle Pictures? (y/n)";
static char option_done[] = "option set done";

/*
 * The uppercase-O options command: walk the message-screen, flash-
 * rate, dwell-rate, spellcast, sound, and pictures settings, each
 * behind a y/n prompt; escape leaves early.  Up/down arrows step the two
 * rates by a thousand.
 */
int open_options_menu(void)
{
    register int key;

    write_message_line(option_message_prompt);
    key = read_key_code();
    if (key == 'y')
        option_scroll_early = 1 - option_scroll_early;
    else if (key == 27)
        return 0;

    clear_message_area();
    write_message_line(option_flash_prompt);
    key = read_key_code();
    if (key == 'y') {
        goto show_flash_rate;
read_flash_rate:
        write_message_line(option_flash_keys);
        key = read_key_code();
        switch (key) {
        case QMAJIK_KEY_UP:
            option_flash_rate += 1000;
            break;
        case QMAJIK_KEY_DOWN:
            option_flash_rate -= 1000;
            break;
        }
show_flash_rate:
        sprintf(shared_message_buffer, option_flash_format,
                option_flash_rate);
        write_message_line(shared_message_buffer);
        if (key != 27)
            goto read_flash_rate;
    } else if (key == 27) {
        return 0;
    }

    write_message_line(option_dwell_prompt);
    key = read_key_code();
    if (key == 'y') {
        goto show_dwell_rate;
read_dwell_rate:
        write_message_line(option_dwell_keys);
        key = read_key_code();
        switch (key) {
        case QMAJIK_KEY_UP:
            option_dwell_rate += 1000;
            break;
        case QMAJIK_KEY_DOWN:
            option_dwell_rate -= 1000;
            break;
        }
show_dwell_rate:
        sprintf(shared_message_buffer, option_dwell_format,
                option_dwell_rate);
        write_message_line(shared_message_buffer);
        if (key != 27)
            goto read_dwell_rate;
    } else if (key == 27) {
        return 0;
    }

    if (default_spellcast_option != 0)
        write_message_line(option_spell_off);
    else
        write_message_line(option_spell_on);
    write_message_line(option_spell_prompt);
    key = read_key_code();
    if (key == 'y')
        default_spellcast_option = 1 - default_spellcast_option;
    else if (key == 27)
        return 0;

    /* The original overwrites the ON/OFF text with the prompt before
       anything is shown; the same happens for pictures below. */
    if (option_sound_enabled != 0)
        strcpy(shared_message_buffer, option_sound_on);
    else
        strcpy(shared_message_buffer, option_sound_off);
    strcpy(shared_message_buffer, option_sound_prompt);
    write_message_line(shared_message_buffer);
    key = read_and_echo_key();
    if (key == 'y')
        option_sound_enabled = 1 - option_sound_enabled;
    else if (key == 27)
        return 0;

    if (option_pictures_enabled != 0)
        strcpy(shared_message_buffer, option_pictures_on);
    else
        strcpy(shared_message_buffer, option_pictures_off);
    strcpy(shared_message_buffer, option_pictures_prompt);
    write_message_line(shared_message_buffer);
    key = read_and_echo_key();
    if (key == 'y')
        option_pictures_enabled = 1 - option_pictures_enabled;
    write_message_line(option_done);
    return 0;
}
/* ===== End inlined source: options.c ===== */
/* ===== Begin inlined source: drawtext.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Text and map-symbol drawing dispatcher recovered from MAJIK.EXE. */

/* Keep the historical non-prototype call so the character is int-promoted. */

enum map_text_glyph {
    MAP_TEXT_RUBBLE_GLYPH = 250,
    MAP_TEXT_RUBBLE_VARIANT_ONE = 242,
    MAP_TEXT_RUBBLE_VARIANT_TWO = 243,
    MAP_TEXT_RUBBLE_VARIANT_THREE = 244,
    MAP_TEXT_RUBBLE_VARIANT_FOUR = 245,
    MAP_TEXT_WALL_GLYPH = 219,
    MAP_TEXT_RUBBLE_TILE_COUNT = 5,
    MAP_TEXT_WALL_TILE_INDEX = 5
};

enum map_text_draw_rule {
    MAP_TEXT_FIRST_TILE_INDEX = 0,
    MAP_TEXT_SECOND_TILE_INDEX = 1,
    MAP_TEXT_THIRD_TILE_INDEX = 2,
    MAP_TEXT_FOURTH_TILE_INDEX = 3,
    MAP_TEXT_DEFAULT_TILE_INDEX = 4,
    MAP_TEXT_COPY_IMAGE_MODE = 0
};

/* The chosen rubble glyph as a word (CHOSEN_RUBBLE, GAME_DATA+0x0a,
   flat 0x4057A); it picks which rubble tile stands in for 0xfa. */
#define chosen_rubble_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))

extern void far * near tile_images[MAP_TEXT_RUBBLE_TILE_COUNT + 1];
extern int near text_colour;
#define rubble_tiles tile_images
#define wall_tile tile_images[MAP_TEXT_WALL_TILE_INDEX]
#define graphics_text_color text_colour

/*
 * Draw a string at the current pen position.  A colour equal to the
 * text colour means ordinary BGI text; any other colour marks a map
 * symbol: the rubble characters (0xfa, 0xf2..0xf5) become the tile
 * the chosen-rubble word selects, 0xdb the wall tile, and anything
 * else a packed glyph.
 */
int draw_game_text(int color, char far *text)
{
    char code;
    unsigned char tile_index;

    if (color == graphics_text_color)
        goto render_text;

    code = *text;
    if (code == (char)MAP_TEXT_RUBBLE_GLYPH ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_ONE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_TWO ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_THREE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_FOUR) {
        switch (chosen_rubble_word) {
        case MAP_TEXT_RUBBLE_VARIANT_ONE:
            tile_index = MAP_TEXT_FIRST_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_TWO:
            tile_index = MAP_TEXT_SECOND_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_THREE:
            tile_index = MAP_TEXT_THIRD_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_FOUR:
            tile_index = MAP_TEXT_FOURTH_TILE_INDEX;
            break;
        default:
            tile_index = MAP_TEXT_DEFAULT_TILE_INDEX;
            break;
        }
        putimage(getx(), gety(), rubble_tiles[tile_index],
                 MAP_TEXT_COPY_IMAGE_MODE);
    } else if (code == (char)MAP_TEXT_WALL_GLYPH) {
        putimage(getx(), gety(), wall_tile, MAP_TEXT_COPY_IMAGE_MODE);
    } else {
        draw_packed_glyph(getx(), gety(), (unsigned char)code);
    }
    goto finished;

render_text:
    setcolor(color);
    outtext(text);

finished:
    return 0;
}

/* The same dispatch as draw_game_text, at an explicit position. */
int draw_game_text_at(int color, int x, int y, char far *text)
{
    char code;
    unsigned char tile_index;

    if (color == graphics_text_color)
        goto render_text;

    code = *text;
    if (code == (char)MAP_TEXT_RUBBLE_GLYPH ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_ONE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_TWO ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_THREE ||
        code == (char)MAP_TEXT_RUBBLE_VARIANT_FOUR) {
        switch (chosen_rubble_word) {
        case MAP_TEXT_RUBBLE_VARIANT_ONE:
            tile_index = MAP_TEXT_FIRST_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_TWO:
            tile_index = MAP_TEXT_SECOND_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_THREE:
            tile_index = MAP_TEXT_THIRD_TILE_INDEX;
            break;
        case MAP_TEXT_RUBBLE_VARIANT_FOUR:
            tile_index = MAP_TEXT_FOURTH_TILE_INDEX;
            break;
        default:
            tile_index = MAP_TEXT_DEFAULT_TILE_INDEX;
            break;
        }
        putimage(x, y, rubble_tiles[tile_index], MAP_TEXT_COPY_IMAGE_MODE);
    } else if (code == (char)MAP_TEXT_WALL_GLYPH) {
        putimage(x, y, wall_tile, MAP_TEXT_COPY_IMAGE_MODE);
    } else {
        draw_packed_glyph(x, y, (unsigned char)code);
    }
    goto finished;

render_text:
    setcolor(color);
    outtextxy(x, y, text);

finished:
    return 0;
}
/* ===== End inlined source: drawtext.c ===== */
/* ===== Begin inlined source: drawbox.c ===== */
#include "qapi.h"
/* Layered viewport-border drawing recovered from MAJIK.EXE. */

struct viewport_type {
    int left;
    int top;
    int right;
    int bottom;
    int clip;
};

extern int near text_colour;
extern int near inner_border_colour;
extern int near accent_border_colour;
extern int near deep_border_colour;
extern int near video_class;
/* The four border colours live in the presentation context:
   TEXT/OUTER_COLOUR 0x522DD, SECOND_COLOUR 0x522E1, THIRD_COLOUR
   0x522ED, INNER_COLOUR 0x522DB. */
#define outer_border_color text_colour
#define inner_border_color inner_border_colour
#define accent_border_color accent_border_colour
#define deep_border_color deep_border_colour


/*
 * Frame the current viewport: rectangles in the outer and inner
 * colours on every adapter; on EGA/VGA (video class 1) four more
 * rings in the accent and deep colours.
 */
int draw_layered_viewport_border(void)
{
    struct viewport_type viewport;

    getviewsettings(&viewport);

    setcolor(outer_border_color);
    setfillstyle(1, outer_border_color);
    setlinestyle(0, 0, 1);
    rectangle(0, 0,
              viewport.right - viewport.left,
              viewport.bottom - viewport.top);

    setcolor(inner_border_color);
    setfillstyle(1, inner_border_color);
    rectangle(1, 1,
              viewport.right - viewport.left - 1,
              viewport.bottom - viewport.top - 1);

    if (video_class != 0 && video_class != 2) {
        setcolor(accent_border_color);
        setfillstyle(1, accent_border_color);
        rectangle(2, 2,
                  viewport.right - viewport.left - 2,
                  viewport.bottom - viewport.top - 2);
        rectangle(3, 3,
                  viewport.right - viewport.left - 3,
                  viewport.bottom - viewport.top - 3);

        setcolor(deep_border_color);
        setfillstyle(1, deep_border_color);
        rectangle(4, 4,
                  viewport.right - viewport.left - 4,
                  viewport.bottom - viewport.top - 4);
        rectangle(5, 5,
                  viewport.right - viewport.left - 5,
                  viewport.bottom - viewport.top - 5);
    }
    return 0;
}
/* ===== End inlined source: drawbox.c ===== */
/* ===== Begin inlined source: waitui.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Modal wait loop recovered from MAJIK.EXE. */


/*
 * The title wait: clear the screen, play sound effect 13, redraw
 * splash picture 0 (the title art; show_splash_art is show_splash_art
 * in the umbrella TU), then replay effect 18 until a key arrives and
 * consume that key.
 */
int run_modal_wait(void)
{
    cleardevice();
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    show_splash_art(0);
    while (bioskey(1) == 0)
        play_sound_effect(QMAJIK_SOUND_PATTERN_NOISE);
    read_key_code();
    return 0;
}
/* ===== End inlined source: waitui.c ===== */
/* ===== Begin inlined source: title.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Title/information screen recovered from MAJIK.EXE. */

extern int near message_x;
extern int near text_colour;
extern int near char_height;
#define title_origin_x message_x
#define title_text_color text_colour
#define title_line_height char_height

#define draw_title_art draw_layered_viewport_border
#define draw_title_text draw_game_text

static char video_mode_line[] = "VGA STD 640x480";
static char alternate_mode_line[] = "CGA AND EGA HI ONLY";
static char copyright_line[] = "  MAJIK (c) copyright 1990/1991";
static char rights_line[] = "  all rights reserved";
static char company_line[] = "  NEUROSPORT (tm)";
static char address_line[] = "  4206 Scott Dr.";
static char city_line[] = "  Rowlett, TX";
/* The trailing 'E' doubles as the text-height sample in graphbuf.c
   and textinit.c. */
char title_continue_line[] = "HIT ANY KEY TO CONTINUE";

/*
 * The mode/copyright screen: border art, the supported-modes lines,
 * the NEUROSPORT copyright block, then wait for a key while replaying
 * sound effect 18.
 */
int show_title_information(void)
{
    cleardevice();
    draw_title_art();

    moveto(title_origin_x, title_line_height * 6);
    draw_title_text(title_text_color, video_mode_line);
    moveto(title_origin_x, title_line_height * 7);
    draw_title_text(title_text_color, alternate_mode_line);
    moveto(title_origin_x, title_line_height * 9);
    draw_title_text(title_text_color, copyright_line);
    moveto(title_origin_x, title_line_height * 10);
    draw_title_text(title_text_color, rights_line);
    moveto(title_origin_x, title_line_height * 11);
    draw_title_text(title_text_color, company_line);
    moveto(title_origin_x, title_line_height * 12);
    draw_title_text(title_text_color, address_line);
    moveto(title_origin_x, title_line_height * 13);
    draw_title_text(title_text_color, city_line);
    moveto(title_origin_x, title_line_height * 15);
    draw_title_text(title_text_color, title_continue_line);

    while (bioskey(1) == 0)
        play_sound_effect(QMAJIK_SOUND_PATTERN_NOISE);
    read_key_code();
    return 0;
}
/* ===== End inlined source: title.c ===== */
/* ===== Begin inlined source: sound.c ===== */
#include "qapi.h"
#include "qconst.h"
/* PC-speaker sound-effect dispatcher recovered from MAJIK.EXE. */

enum sound_sequence_rule {
    SOUND_OPTION_GAP_BYTES = 2,
    SOUND_DESCENDING_PAUSE = 40,
    SOUND_LAYERED_CRASH_REPETITIONS = 10,
    SOUND_REPEATED_CRASH_REPETITIONS = 6,
    SOUND_SHORT_CRACKLE_REPETITIONS = 4,
    SOUND_LONG_CRACKLE_REPETITIONS = 8,
    SOUND_RISING_CRACKLE_REPETITIONS = 2,
    SOUND_HIGH_HISS_SAMPLES = 150,
    SOUND_RANDOM_PULSE_SAMPLES = 100,
    SOUND_REPEATED_PAIR_COUNT = 15,
    SOUND_BIOS_KEY_READY = 1,
    SOUND_ONE_TICK_DELAY = 1,
    SOUND_PULSE_PAUSE = 50,
    SOUND_SHORT_PULSE_PAUSE = 20,
    SOUND_TRIPLE_PULSE_PAUSE = 110,
    SOUND_RANDOM_CRACKLE_RANGE = 10,
    SOUND_RANDOM_CRACKLE_BASE = 20,
    SOUND_HIGH_HISS_RANGE = 7000,
    SOUND_HIGH_HISS_BASE = 6000,
    SOUND_FIRST_PULSE_RANGE = 8000,
    SOUND_FIRST_PULSE_BASE = 2000,
    SOUND_SECOND_PULSE_RANGE = 4000,
    SOUND_SECOND_PULSE_BASE = 200,
    SOUND_WIDE_HISS_RANGE = 31000,
    SOUND_WIDE_HISS_BASE = 21,
    SOUND_TIMED_HISS_SAMPLES = 2400,
    SOUND_CONTINUOUS_HISS_SAMPLES = 24000,
    SOUND_DESCENDING_HISS_SAMPLES = 30000,
    SOUND_RISE_START_FREQUENCY = 1000,
    SOUND_RISE_END_FREQUENCY = 14000,
    SOUND_RISE_FREQUENCY_STEP = 2000,
    SOUND_RISE_SECOND_TONE_OFFSET = 1000
};

enum sound_noise_burst {
    SOUND_DESCENT_HIGH_BASE = 500,
    SOUND_DESCENT_HIGH_WIDTH = 200,
    SOUND_DESCENT_HIGH_DURATION = 120,
    SOUND_DESCENT_MIDDLE_BASE = 200,
    SOUND_DESCENT_MIDDLE_WIDTH = 100,
    SOUND_DESCENT_MIDDLE_DURATION = 180,
    SOUND_DESCENT_LOW_BASE = 100,
    SOUND_DESCENT_LOW_WIDTH = 50,
    SOUND_DESCENT_LOW_DURATION = 300,
    SOUND_CRACKLE_BASE = 20,
    SOUND_CRACKLE_WIDTH = 1,
    SOUND_CRACKLE_DURATION = 300,
    SOUND_LONG_CRACKLE_WIDTH = 5,
    SOUND_LONG_CRACKLE_DURATION = 3000,
    SOUND_CRASH_HIGH_BASE = 10000,
    SOUND_CRASH_HIGH_WIDTH = 3000,
    SOUND_CRASH_MIDDLE_BASE = 5000,
    SOUND_CRASH_MIDDLE_WIDTH = 500,
    SOUND_CRASH_LAYER_DURATION = 300,
    SOUND_CRASH_TAIL_WIDTH = 5000,
    SOUND_CRASH_TAIL_DURATION = 9000,
    SOUND_ALTERNATING_NOISE_BASE = 300,
    SOUND_ALTERNATING_NOISE_WIDTH = 200,
    SOUND_ALTERNATING_NOISE_DURATION = 60,
    SOUND_COMPLEX_NOISE_BASE = 7000,
    SOUND_COMPLEX_NOISE_WIDTH = 250,
    SOUND_COMPLEX_NOISE_DURATION = 18000,
    SOUND_LONG_NOISE_DURATION = 30000,
    SOUND_DESCENDING_CRASH_BASE = 9000,
    SOUND_DESCENDING_CRASH_WIDTH = 4000,
    SOUND_DESCENDING_CRASH_DURATION = 15000,
    SOUND_TRIPLE_PULSE_BASE = 500,
    SOUND_TRIPLE_PULSE_WIDTH = 500,
    SOUND_TRIPLE_PULSE_DURATION = 3600,
    SOUND_PATTERN_LOW_BASE = 40,
    SOUND_PATTERN_MIDDLE_BASE = 100,
    SOUND_PATTERN_WIDTH = 4,
    SOUND_PATTERN_DURATION = 30000,
    SOUND_PAIR_FIRST_BASE = 5800,
    SOUND_PAIR_FIRST_WIDTH = 3000,
    SOUND_PAIR_SECOND_BASE = 6400,
    SOUND_PAIR_SECOND_WIDTH = 2000,
    SOUND_PAIR_DURATION = 1500,
    SOUND_PATTERN_C_BASE = 130,
    SOUND_PATTERN_F_BASE = 174,
    SOUND_PATTERN_A_BASE = 220
};

enum sound_tone_rule {
    SOUND_ALTERNATING_LOW_FREQUENCY = 20,
    SOUND_ALTERNATING_HIGH_FREQUENCY = 50,
    SOUND_ALTERNATING_DELAY = 50,
    SOUND_ALTERNATING_REPETITIONS = 3,
    SOUND_RISE_TONE_DELAY = 2,
    SOUND_RISE_TONE_REPETITIONS = 10,
    SOUND_COMPLEX_FIRST_LOW = 2000,
    SOUND_COMPLEX_FIRST_HIGH = 5000,
    SOUND_COMPLEX_FIRST_DELAY = 50,
    SOUND_COMPLEX_FIRST_REPETITIONS = 2,
    SOUND_COMPLEX_SECOND_LOW = 6000,
    SOUND_COMPLEX_SECOND_HIGH = 9000,
    SOUND_COMPLEX_SECOND_REPETITIONS = 4,
    SOUND_COMPLEX_SWEEP_END = 7000,
    SOUND_COMPLEX_SWEEP_DELAY = 5,
    SOUND_COMPLEX_SWEEP_STEP = 40,
    SOUND_DOUBLE_SWEEP_FIRST_START = 500,
    SOUND_DOUBLE_SWEEP_FIRST_END = 1000,
    SOUND_DOUBLE_SWEEP_FIRST_DELAY = 10,
    SOUND_DOUBLE_SWEEP_FIRST_STEP = 100,
    SOUND_DOUBLE_SWEEP_SECOND_END = 1200,
    SOUND_DOUBLE_SWEEP_SECOND_DELAY = 20,
    SOUND_DOUBLE_SWEEP_SECOND_STEP = 50,
    SOUND_PAIR_DESCENT_HIGH_LOW = 9500,
    SOUND_PAIR_DESCENT_HIGH_HIGH = 10000,
    SOUND_PAIR_DESCENT_LOW_LOW = 9000,
    SOUND_PAIR_DESCENT_DELAY = 10,
    SOUND_PAIR_DESCENT_REPETITIONS = 35,
    SOUND_TRIPLE_SWEEP_START = 60,
    SOUND_TRIPLE_SWEEP_FIRST_END = 100,
    SOUND_TRIPLE_SWEEP_SECOND_END = 200,
    SOUND_TRIPLE_SWEEP_THIRD_END = 300,
    SOUND_TRIPLE_SWEEP_DELAY = 10,
    SOUND_TRIPLE_SWEEP_STEP = 10
};

/* These durations exceed Turbo C's 16-bit int/enum range.  Keeping the
   unsuffixed decimal spelling preserves the original long argument type. */
#define SOUND_PATTERN_OPENING_DURATION 42000
#define SOUND_PATTERN_MIDDLE_DURATION 36000
#define SOUND_PATTERN_LONG_DURATION 60000

extern int near option_sound_enabled;
extern unsigned int near machine_pace;
#define sound_enabled option_sound_enabled
#define sound_speed_divisor machine_pace


/*
 * Play PC-speaker effect 0..20, each built from random-noise bursts
 * (play_random_noise), tone sweeps, and alternating tones.  Effects
 * 11, 12, and 14 divide their length by the machine-speed class;
 * 18 and 20 poll the keyboard so a keypress cuts them short.
 */
int play_sound_effect(qmajik_sound_effect effect)
{
    register unsigned int sequence_step;

    if (sound_enabled == 0)
        return 0;

    switch (effect) {
        case QMAJIK_SOUND_BURST_DESCENDING:
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            break;

        case QMAJIK_SOUND_CRASH_LAYERED:
            for (sequence_step = 0;
                 sequence_step < SOUND_LAYERED_CRASH_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(SOUND_CRASH_HIGH_BASE,
                                  SOUND_CRASH_HIGH_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
                play_random_noise(SOUND_CRASH_MIDDLE_BASE,
                                  SOUND_CRASH_MIDDLE_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
            }
            play_random_noise(SOUND_CRASH_HIGH_BASE,
                              SOUND_CRASH_TAIL_WIDTH,
                              SOUND_CRASH_TAIL_DURATION);
            break;

        case QMAJIK_SOUND_CRACKLE_SHORT:
            for (sequence_step = 0;
                 sequence_step < SOUND_SHORT_CRACKLE_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(SOUND_CRACKLE_BASE,
                                  SOUND_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_LONG_CRACKLE_DURATION);
            }
            break;

        case QMAJIK_SOUND_CRASH_REPEATED:
            for (sequence_step = 0;
                 sequence_step < SOUND_REPEATED_CRASH_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(SOUND_CRASH_HIGH_BASE,
                                  SOUND_CRASH_HIGH_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
                play_random_noise(SOUND_CRASH_MIDDLE_BASE,
                                  SOUND_CRASH_MIDDLE_WIDTH,
                                  SOUND_CRASH_LAYER_DURATION);
            }
            break;

        case QMAJIK_SOUND_HISS_HIGH_RANDOM:
            for (sequence_step = 0;
                 sequence_step < SOUND_HIGH_HISS_SAMPLES;
                 ++sequence_step) {
                sound(rand() % SOUND_HIGH_HISS_RANGE + SOUND_HIGH_HISS_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            break;

        case QMAJIK_SOUND_ALTERNATING_NOISE:
            play_random_noise(SOUND_ALTERNATING_NOISE_BASE,
                              SOUND_ALTERNATING_NOISE_WIDTH,
                              SOUND_ALTERNATING_NOISE_DURATION);
            play_alternating_tones(SOUND_ALTERNATING_LOW_FREQUENCY,
                                   SOUND_ALTERNATING_HIGH_FREQUENCY,
                                   SOUND_ALTERNATING_DELAY,
                                   SOUND_ALTERNATING_REPETITIONS);
            break;

        case QMAJIK_SOUND_ALTERNATING_RISE:
            for (sequence_step = SOUND_RISE_START_FREQUENCY;
                 sequence_step < SOUND_RISE_END_FREQUENCY;
                 sequence_step = sequence_step + SOUND_RISE_FREQUENCY_STEP)
                play_alternating_tones(
                    sequence_step,
                    sequence_step + SOUND_RISE_SECOND_TONE_OFFSET,
                    SOUND_RISE_TONE_DELAY, SOUND_RISE_TONE_REPETITIONS);
            break;

        case QMAJIK_SOUND_RISING_COMPLEX:
            play_alternating_tones(SOUND_COMPLEX_FIRST_LOW,
                                   SOUND_COMPLEX_FIRST_HIGH,
                                   SOUND_COMPLEX_FIRST_DELAY,
                                   SOUND_COMPLEX_FIRST_REPETITIONS);
            play_alternating_tones(SOUND_COMPLEX_SECOND_LOW,
                                   SOUND_COMPLEX_SECOND_HIGH,
                                   SOUND_COMPLEX_FIRST_DELAY,
                                   SOUND_COMPLEX_SECOND_REPETITIONS);
            play_tone_sweep(SOUND_COMPLEX_SECOND_LOW,
                            SOUND_COMPLEX_SWEEP_END,
                            SOUND_COMPLEX_SWEEP_DELAY,
                            SOUND_COMPLEX_SWEEP_STEP);
            play_random_noise(SOUND_COMPLEX_NOISE_BASE,
                              SOUND_COMPLEX_NOISE_WIDTH,
                              SOUND_COMPLEX_NOISE_DURATION);
            break;

        case QMAJIK_SOUND_SWEEP_DOUBLE:
            play_tone_sweep(SOUND_DOUBLE_SWEEP_FIRST_START,
                            SOUND_DOUBLE_SWEEP_FIRST_END,
                            SOUND_DOUBLE_SWEEP_FIRST_DELAY,
                            SOUND_DOUBLE_SWEEP_FIRST_STEP);
            play_tone_sweep(SOUND_DOUBLE_SWEEP_FIRST_END,
                            SOUND_DOUBLE_SWEEP_SECOND_END,
                            SOUND_DOUBLE_SWEEP_SECOND_DELAY,
                            SOUND_DOUBLE_SWEEP_SECOND_STEP);
            break;

        case QMAJIK_SOUND_PULSES_RANDOM:
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_PULSE_PAUSE);
            for (sequence_step = 0;
                 sequence_step < SOUND_RANDOM_PULSE_SAMPLES;
                 ++sequence_step) {
                sound(rand() % SOUND_FIRST_PULSE_RANGE +
                      SOUND_FIRST_PULSE_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            nosound();
            delay(SOUND_SHORT_PULSE_PAUSE);
            for (sequence_step = 0;
                 sequence_step < SOUND_RANDOM_PULSE_SAMPLES;
                 ++sequence_step) {
                sound(rand() % SOUND_SECOND_PULSE_RANGE +
                      SOUND_SECOND_PULSE_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            break;

        case QMAJIK_SOUND_NOISE_LONG:
            play_random_noise(SOUND_CRASH_HIGH_BASE,
                              SOUND_CRASH_HIGH_WIDTH,
                              SOUND_LONG_NOISE_DURATION);
            break;

        case QMAJIK_SOUND_HISS_TIMED:
            for (sequence_step = 0;
                 sequence_step <
                     SOUND_TIMED_HISS_SAMPLES / sound_speed_divisor;
                 ++sequence_step) {
                sound(rand() % SOUND_WIDE_HISS_RANGE + SOUND_WIDE_HISS_BASE);
                delay(SOUND_ONE_TICK_DELAY);
            }
            break;

        case QMAJIK_SOUND_HISS_CONTINUOUS:
            for (sequence_step = 0;
                 sequence_step <
                     SOUND_CONTINUOUS_HISS_SAMPLES / sound_speed_divisor;
                 ++sequence_step)
                sound(rand() % SOUND_WIDE_HISS_RANGE + SOUND_WIDE_HISS_BASE);
            break;

        case QMAJIK_SOUND_PAIRS_DESCENDING:
            play_alternating_tones(SOUND_PAIR_DESCENT_HIGH_LOW,
                                   SOUND_PAIR_DESCENT_HIGH_HIGH,
                                   SOUND_PAIR_DESCENT_DELAY,
                                   SOUND_PAIR_DESCENT_REPETITIONS);
            play_alternating_tones(SOUND_PAIR_DESCENT_LOW_LOW,
                                   SOUND_PAIR_DESCENT_HIGH_LOW,
                                   SOUND_PAIR_DESCENT_DELAY,
                                   SOUND_PAIR_DESCENT_REPETITIONS);
            break;

        case QMAJIK_SOUND_CRACKLE_DESCENDING:
            play_random_noise(SOUND_DESCENT_HIGH_BASE,
                              SOUND_DESCENT_HIGH_WIDTH,
                              SOUND_DESCENT_HIGH_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_MIDDLE_BASE,
                              SOUND_DESCENT_MIDDLE_WIDTH,
                              SOUND_DESCENT_MIDDLE_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            play_random_noise(SOUND_DESCENT_LOW_BASE,
                              SOUND_DESCENT_LOW_WIDTH,
                              SOUND_DESCENT_LOW_DURATION);
            delay(SOUND_DESCENDING_PAUSE);
            for (sequence_step = 0;
                 sequence_step < SOUND_LONG_CRACKLE_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(SOUND_CRACKLE_BASE,
                                  SOUND_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_LONG_CRACKLE_DURATION);
            }
            for (sequence_step = 0;
                 sequence_step <
                     SOUND_DESCENDING_HISS_SAMPLES / sound_speed_divisor;
                 ++sequence_step)
                sound(rand() % SOUND_WIDE_HISS_RANGE + SOUND_WIDE_HISS_BASE);
            play_random_noise(SOUND_DESCENDING_CRASH_BASE,
                              SOUND_DESCENDING_CRASH_WIDTH,
                              SOUND_DESCENDING_CRASH_DURATION);
            break;

        case QMAJIK_SOUND_CRACKLE_RISING:
            for (sequence_step = 0;
                 sequence_step < SOUND_RISING_CRACKLE_REPETITIONS;
                 ++sequence_step) {
                play_random_noise(SOUND_CRACKLE_BASE,
                                  SOUND_CRACKLE_WIDTH,
                                  SOUND_CRACKLE_DURATION);
                play_random_noise(rand() % SOUND_RANDOM_CRACKLE_RANGE +
                                      SOUND_RANDOM_CRACKLE_BASE,
                                  SOUND_LONG_CRACKLE_WIDTH,
                                  SOUND_LONG_CRACKLE_DURATION);
            }
            for (sequence_step = SOUND_RISE_START_FREQUENCY;
                 sequence_step < SOUND_RISE_END_FREQUENCY;
                 sequence_step = sequence_step + SOUND_RISE_FREQUENCY_STEP)
                play_alternating_tones(
                    sequence_step,
                    sequence_step + SOUND_RISE_SECOND_TONE_OFFSET,
                    SOUND_RISE_TONE_DELAY, SOUND_RISE_TONE_REPETITIONS);
            break;

        case QMAJIK_SOUND_SWEEPS_THREE:
            play_tone_sweep(SOUND_TRIPLE_SWEEP_START,
                            SOUND_TRIPLE_SWEEP_FIRST_END,
                            SOUND_TRIPLE_SWEEP_DELAY,
                            SOUND_TRIPLE_SWEEP_STEP);
            delay(SOUND_SHORT_PULSE_PAUSE);
            play_tone_sweep(SOUND_TRIPLE_SWEEP_START,
                            SOUND_TRIPLE_SWEEP_SECOND_END,
                            SOUND_TRIPLE_SWEEP_DELAY,
                            SOUND_TRIPLE_SWEEP_STEP);
            delay(SOUND_SHORT_PULSE_PAUSE);
            play_tone_sweep(SOUND_TRIPLE_SWEEP_START,
                            SOUND_TRIPLE_SWEEP_THIRD_END,
                            SOUND_TRIPLE_SWEEP_DELAY,
                            SOUND_TRIPLE_SWEEP_STEP);
            break;

        case QMAJIK_SOUND_PULSES_THREE:
            play_random_noise(SOUND_TRIPLE_PULSE_BASE,
                              SOUND_TRIPLE_PULSE_WIDTH,
                              SOUND_TRIPLE_PULSE_DURATION);
            nosound();
            delay(SOUND_TRIPLE_PULSE_PAUSE);
            play_random_noise(SOUND_TRIPLE_PULSE_BASE,
                              SOUND_TRIPLE_PULSE_WIDTH,
                              SOUND_TRIPLE_PULSE_DURATION);
            nosound();
            delay(SOUND_TRIPLE_PULSE_PAUSE);
            play_random_noise(SOUND_TRIPLE_PULSE_BASE,
                              SOUND_TRIPLE_PULSE_WIDTH,
                              SOUND_TRIPLE_PULSE_DURATION);
            break;

        case QMAJIK_SOUND_PATTERN_NOISE:
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_MIDDLE_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_LOW_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            break;

        case QMAJIK_SOUND_PAIRS_REPEATED:
            for (sequence_step = 0;
                 sequence_step < SOUND_REPEATED_PAIR_COUNT;
                 ++sequence_step) {
                play_random_noise(SOUND_PAIR_FIRST_BASE,
                                  SOUND_PAIR_FIRST_WIDTH,
                                  SOUND_PAIR_DURATION);
                play_random_noise(SOUND_PAIR_SECOND_BASE,
                                  SOUND_PAIR_SECOND_WIDTH,
                                  SOUND_PAIR_DURATION);
            }
            break;

        case QMAJIK_SOUND_PATTERN_TONES:
            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_MIDDLE_DURATION);
            if (bioskey(SOUND_BIOS_KEY_READY))
                break;

            play_random_noise(SOUND_PATTERN_C_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_OPENING_DURATION);
            nosound();
            delay(SOUND_PULSE_PAUSE);
            play_random_noise(SOUND_PATTERN_F_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            play_random_noise(SOUND_PATTERN_A_BASE,
                              SOUND_PATTERN_WIDTH,
                              SOUND_PATTERN_LONG_DURATION);
            break;
    }

    nosound();
    return 0;
}
/* ===== End inlined source: sound.c ===== */
/* ===== Begin inlined source: noise.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Random PC-speaker noise effect recovered from MAJIK.EXE. */

#define NOISE_RANDOM() ((unsigned)rand())
extern unsigned int near machine_pace;
#define tick_divisor machine_pace

/*
 * Random speaker noise: duration/divisor samples drawn uniformly from
 * [base - width/2, base - width/2 + width), then silence.  The divisor
 * is the machine-speed class from the boot calibration.
 */
int play_random_noise(qmajik_speaker_frequency base,
                      qmajik_noise_width width,
                      qmajik_sound_duration duration)
{
    register unsigned count;

    for (count = 0; count < duration / tick_divisor; ++count)
        sound(NOISE_RANDOM() % width + base - (width >> 1));
    nosound();
    return 0;
}
/* ===== End inlined source: noise.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_DISPLAY
/* ===== Begin inlined source: coreutil.c ===== */
#if !defined(QMAJIK_SEGMENT) || \
        QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#endif
#include "qapi.h"
#include "gstate.h"
#include "records.h"
/* Small game-owned leaf routines recovered directly from MAJIK.EXE. */

#include "coredef.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Clamp a panel coordinate to the 0..34 band (shims: 0x56B0). */
int clamp_panel_row(int panel_row)
{
    panel_row = panel_row < 0 ? 0 : panel_row;
    panel_row = panel_row > CORE_PANEL_ROW_MAXIMUM
        ? CORE_PANEL_ROW_MAXIMUM
        : panel_row;
    return panel_row;
}

/* Clamp a panel coordinate to the 0..76 band (shims: 0x56DD). */
int clamp_panel_column(int panel_column)
{
    panel_column = panel_column < 0 ? 0 : panel_column;
    panel_column = panel_column > CORE_PANEL_COLUMN_MAXIMUM
        ? CORE_PANEL_COLUMN_MAXIMUM
        : panel_column;
    return panel_column;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* The item factory's byte clear (image 0xD5D1; catalog 17). */
int clear_bytes(char far *where, int count)
{
    int index;

    for (index = 0; index < count; ++index) {
        *where = 0;
        ++where;
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Clamp a map row to the 0..99 grid. */
int clamp_map_row(int map_row)
{
    map_row = map_row < 0 ? 0 : map_row;
    map_row = map_row > QMAJIK_LAST_MAP_ROW ? QMAJIK_LAST_MAP_ROW : map_row;
    return map_row;
}

/* Clamp a map column to the 0..49 grid. */
int clamp_map_column(int map_column)
{
    map_column = map_column < 0 ? 0 : map_column;
    map_column = map_column > QMAJIK_LAST_MAP_COLUMN
                     ? QMAJIK_LAST_MAP_COLUMN : map_column;
    return map_column;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* The runtime's own far string copy (image 0x1D058; catalog COPY_TO). */
int strcpy(char far *destination, char far *source)
{
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}

/* Far string append (image 0x1D08A; catalog APPEND_TO). */
int strcat(char far *destination, char far *source)
{
    while (*destination != 0)
        ++destination;
    while (*source != 0) {
        *destination = *source;
        ++source;
        ++destination;
    }
    *destination = 0;
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Effect-total callback (image 0x21C84): add the record's magnitude to
   the running total.  The candidate the total is being computed for
   arrives as a far-pointer word pair and is not read. */
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount)
{
    return record->magnitude + amount;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_COMMANDS
/* Far string length (image 0x1D0CA; catalog MEASURE_STRING). */
int strlen(char far *text)
{
    int length;

    length = 0;
    while (*text != 0) {
        ++length;
        ++text;
    }
    return length;
}

/* Far string comparison: zero when equal, one otherwise. */
int text_different(char far *left, char far *right)
{
    while (*left != 0) {
        if (*left != *right)
            goto different;
        ++left;
        ++right;
    }
    if (*right == 0)
        return 0;
different:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
/* True inside the playable map area, rows 1..98 and columns 1..48
   (image 0x9854; catalog IN_BOUNDS). */
int position_in_bounds(int row, int column)
{
    return column <= CORE_INTERIOR_COLUMN_MAXIMUM && column >= 1 &&
           row <= CORE_INTERIOR_ROW_MAXIMUM && row >= 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_CELL_LISTS
#define core_map_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Set a square's kind word to 2 (image 0xB980; catalog MARK_SQUARE).  Every
   recovered caller also supplies a level/context word, which this operation
   does not need. */
int mark_square(int row, int column, int ignored_level)
{
    core_map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

#undef core_map_grid
#endif

/* Creature-record view (catalog 3). */
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Clear mode bits on a creature, unless it is no longer there. */
int clear_other_flags(qmajik_actor far *record, unsigned char mask)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) == 0)
        record->modes &= ~mask;
    return 1;
}
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Roll `rolls` dice of `sides` faces onto a base (image 0x5923;
   catalog ROLL_DICE_POOL); zero faces returns the base alone. */
int roll_dice_total(int base, int rolls, int sides)
{
    int index;
    int total;

    total = 0;
    if (sides == 0)
        return base;
    for (index = 0; index < rolls; ++index)
        total += random_below(sides);
    return base + total;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_DISPLAY
/* Sweep the speaker from one frequency toward another in fixed steps. */
int play_tone_sweep(qmajik_speaker_frequency frequency,
                    qmajik_speaker_frequency end,
                    qmajik_tone_delay duration, int step)
{
    for (; frequency < end; frequency = frequency + step) {
        sound(frequency);
        delay(duration);
    }
    nosound();
    return 0;
}

/* Alternate two speaker tones a fixed number of times. */
int play_alternating_tones(qmajik_speaker_frequency first_frequency,
                           qmajik_speaker_frequency second_frequency,
                           qmajik_tone_delay duration, int repeats)
{
    int index;

    for (index = 0; index < repeats; ++index) {
        sound(first_frequency);
        delay(duration);
        sound(second_frequency);
        delay(duration);
    }
    nosound();
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Replace every character of a string with a random one from the
   58-character run starting at '@' (image 0xDECF). */
int randomize_text(char far *text)
{
    int index;

    for (index = 0; text[index] != 0; ++index) {
        text[index] = (char)random_below(CORE_RANDOM_TEXT_CHARACTER_COUNT) +
            '@';
    }
    return 0;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Decay a record's magnitude by a tenth each tick; unlink and recycle
   it from its square once the magnitude runs out. */
int decay_record(qmajik_pool_record far *owner,
                 qmajik_pool_record far *record)
{
    record->magnitude -= record->magnitude / CORE_RECORD_DECAY_DIVISOR;
    if (record->magnitude <= 0)
        unlink_and_recycle_record(owner);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* A record holding three far pointers and a trailing word from +0x0e
   on; not matched to a catalog family, so it remains private here. */
struct pointer_flags {
    char before_pointers[CORE_POINTER_RECORD_PREFIX_BYTES];
    void far *large;           /* +0x0e */
    void far *medium;          /* +0x12 */
    void far *small;           /* +0x16 */
    int extra;                 /* +0x1a */
};

/* Build a nibble-spaced mask of which of the record's three pointers
   and trailing word are set. */
unsigned pointer_flag_mask(struct pointer_flags far *record)
{
    unsigned pointer_mask;

    pointer_mask = 0;
    if (record->small != 0)
        pointer_mask |= CORE_POINTER_SMALL_PRESENT;
    if (record->medium != 0)
        pointer_mask |= CORE_POINTER_MEDIUM_PRESENT;
    if (record->large != 0)
        pointer_mask |= CORE_POINTER_LARGE_PRESENT;
    if (record->extra != 0)
        pointer_mask |= CORE_POINTER_EXTRA_PRESENT;
    return pointer_mask;
}
#endif
#endif
/* ===== End inlined source: coreutil.c ===== */
#undef QMAJIK_SEGMENT

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: textinit.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Graphics text-layout initialization recovered from MAJIK.EXE. */

#include "textinit.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/*
 * When the video class is CGA colour, switch the text layout to graph
 * mode 0 (320x200 colour): 35-character lines, fixed 9x9 cell,
 * measured text metrics, and swap the game's run/region/wipe images
 * for the mode-local set kept in gfxinit.c.
 */
int initialize_graphics_text_layout(void)
{
    void far *image_to_swap;

    if (layout_video_class == TEXT_LAYOUT_CGA_COLOUR_CLASS) {
        setgraphmode(TEXT_LAYOUT_NORMAL_GRAPH_MODE);
        message_line_limit = TEXT_LAYOUT_NORMAL_LINE_LIMIT;
        view_frame_left = TEXT_LAYOUT_NORMAL_FRAME_NUMERATOR;
        view_frame_right = TEXT_LAYOUT_NORMAL_FRAME_DENOMINATOR;
        settextjustify(TEXT_LAYOUT_LEFT_JUSTIFIED,
                       TEXT_LAYOUT_VERTICALLY_CENTRED);
        setusercharsize(TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT,
                        TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT);
        settextstyle(TEXT_LAYOUT_DEFAULT_FONT, TEXT_LAYOUT_HORIZONTAL_TEXT,
                     TEXT_LAYOUT_DEFAULT_TEXT_SIZE);
        setusercharsize(view_frame_left, view_frame_right,
                        view_frame_top, view_frame_bottom);
        layout_step_down = TEXT_LAYOUT_FIXED_CELL_PIXELS;
        layout_step_across = TEXT_LAYOUT_FIXED_CELL_PIXELS;
        layout_character_height = textheight(text_height_sample) + 1;
        layout_message_x = textwidth(text_width_sample) + 1;

        image_to_swap = shared_game_state.view_wipe_image;
        shared_game_state.view_wipe_image = mode_cell_wipe_image;
        mode_cell_wipe_image = image_to_swap;

        image_to_swap = shared_game_state.view_run_image;
        shared_game_state.view_run_image = mode_run_image;
        mode_run_image = image_to_swap;

        image_to_swap = shared_game_state.view_region_buffer;
        shared_game_state.view_region_buffer = mode_region_image;
        mode_region_image = image_to_swap;

        layout_region_squares = TEXT_LAYOUT_NORMAL_REGION_SQUARES;
        layout_run_limit = TEXT_LAYOUT_NORMAL_RUN_LIMIT;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/*
 * The reverse switch: back to graph mode 4 (640x200), 60-character
 * lines, cell measured from the sample letters, the image sets
 * swapped back, and the layered border redrawn
 * (draw_layered_viewport_border is draw_layered_viewport_border).
 */
int initialize_alternate_text_layout(void)
{
    void far *image_to_swap;

    if (layout_video_class == TEXT_LAYOUT_CGA_COLOUR_CLASS) {
        setgraphmode(TEXT_LAYOUT_ALTERNATE_GRAPH_MODE);
        message_line_limit = TEXT_LAYOUT_ALTERNATE_LINE_LIMIT;
        view_frame_left = TEXT_LAYOUT_ALTERNATE_FRAME_NUMERATOR;
        view_frame_right = TEXT_LAYOUT_ALTERNATE_FRAME_DENOMINATOR;
        settextjustify(TEXT_LAYOUT_LEFT_JUSTIFIED,
                       TEXT_LAYOUT_VERTICALLY_CENTRED);
        setusercharsize(TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT,
                        TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT);
        settextstyle(TEXT_LAYOUT_DEFAULT_FONT, TEXT_LAYOUT_HORIZONTAL_TEXT,
                     TEXT_LAYOUT_DEFAULT_TEXT_SIZE);
        setusercharsize(view_frame_left, view_frame_right,
                        view_frame_top, view_frame_bottom);
        layout_step_down = textheight(text_height_sample) + 1;
        layout_step_across = textwidth(text_width_sample) + 1;
        layout_character_height = layout_step_down;
        layout_message_x = layout_step_across;

        image_to_swap = shared_game_state.view_wipe_image;
        shared_game_state.view_wipe_image = mode_cell_wipe_image;
        mode_cell_wipe_image = image_to_swap;

        image_to_swap = shared_game_state.view_run_image;
        shared_game_state.view_run_image = mode_run_image;
        mode_run_image = image_to_swap;

        image_to_swap = shared_game_state.view_region_buffer;
        shared_game_state.view_region_buffer = mode_region_image;
        mode_region_image = image_to_swap;

        layout_region_squares = TEXT_LAYOUT_ALTERNATE_REGION_SQUARES;
        layout_run_limit = TEXT_LAYOUT_ALTERNATE_RUN_LIMIT;
        draw_layered_viewport_border();
    }
    return 0;
}
#endif
/* ===== End inlined source: textinit.c ===== */
#undef QMAJIK_PART
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: textinit.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Graphics text-layout initialization recovered from MAJIK.EXE. */

#include "textinit.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/*
 * When the video class is CGA colour, switch the text layout to graph
 * mode 0 (320x200 colour): 35-character lines, fixed 9x9 cell,
 * measured text metrics, and swap the game's run/region/wipe images
 * for the mode-local set kept in gfxinit.c.
 */
int initialize_graphics_text_layout(void)
{
    void far *image_to_swap;

    if (layout_video_class == TEXT_LAYOUT_CGA_COLOUR_CLASS) {
        setgraphmode(TEXT_LAYOUT_NORMAL_GRAPH_MODE);
        message_line_limit = TEXT_LAYOUT_NORMAL_LINE_LIMIT;
        view_frame_left = TEXT_LAYOUT_NORMAL_FRAME_NUMERATOR;
        view_frame_right = TEXT_LAYOUT_NORMAL_FRAME_DENOMINATOR;
        settextjustify(TEXT_LAYOUT_LEFT_JUSTIFIED,
                       TEXT_LAYOUT_VERTICALLY_CENTRED);
        setusercharsize(TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT,
                        TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT);
        settextstyle(TEXT_LAYOUT_DEFAULT_FONT, TEXT_LAYOUT_HORIZONTAL_TEXT,
                     TEXT_LAYOUT_DEFAULT_TEXT_SIZE);
        setusercharsize(view_frame_left, view_frame_right,
                        view_frame_top, view_frame_bottom);
        layout_step_down = TEXT_LAYOUT_FIXED_CELL_PIXELS;
        layout_step_across = TEXT_LAYOUT_FIXED_CELL_PIXELS;
        layout_character_height = textheight(text_height_sample) + 1;
        layout_message_x = textwidth(text_width_sample) + 1;

        image_to_swap = shared_game_state.view_wipe_image;
        shared_game_state.view_wipe_image = mode_cell_wipe_image;
        mode_cell_wipe_image = image_to_swap;

        image_to_swap = shared_game_state.view_run_image;
        shared_game_state.view_run_image = mode_run_image;
        mode_run_image = image_to_swap;

        image_to_swap = shared_game_state.view_region_buffer;
        shared_game_state.view_region_buffer = mode_region_image;
        mode_region_image = image_to_swap;

        layout_region_squares = TEXT_LAYOUT_NORMAL_REGION_SQUARES;
        layout_run_limit = TEXT_LAYOUT_NORMAL_RUN_LIMIT;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/*
 * The reverse switch: back to graph mode 4 (640x200), 60-character
 * lines, cell measured from the sample letters, the image sets
 * swapped back, and the layered border redrawn
 * (draw_layered_viewport_border is draw_layered_viewport_border).
 */
int initialize_alternate_text_layout(void)
{
    void far *image_to_swap;

    if (layout_video_class == TEXT_LAYOUT_CGA_COLOUR_CLASS) {
        setgraphmode(TEXT_LAYOUT_ALTERNATE_GRAPH_MODE);
        message_line_limit = TEXT_LAYOUT_ALTERNATE_LINE_LIMIT;
        view_frame_left = TEXT_LAYOUT_ALTERNATE_FRAME_NUMERATOR;
        view_frame_right = TEXT_LAYOUT_ALTERNATE_FRAME_DENOMINATOR;
        settextjustify(TEXT_LAYOUT_LEFT_JUSTIFIED,
                       TEXT_LAYOUT_VERTICALLY_CENTRED);
        setusercharsize(TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT,
                        TEXT_LAYOUT_SCALE_UNIT, TEXT_LAYOUT_SCALE_UNIT);
        settextstyle(TEXT_LAYOUT_DEFAULT_FONT, TEXT_LAYOUT_HORIZONTAL_TEXT,
                     TEXT_LAYOUT_DEFAULT_TEXT_SIZE);
        setusercharsize(view_frame_left, view_frame_right,
                        view_frame_top, view_frame_bottom);
        layout_step_down = textheight(text_height_sample) + 1;
        layout_step_across = textwidth(text_width_sample) + 1;
        layout_character_height = layout_step_down;
        layout_message_x = layout_step_across;

        image_to_swap = shared_game_state.view_wipe_image;
        shared_game_state.view_wipe_image = mode_cell_wipe_image;
        mode_cell_wipe_image = image_to_swap;

        image_to_swap = shared_game_state.view_run_image;
        shared_game_state.view_run_image = mode_run_image;
        mode_run_image = image_to_swap;

        image_to_swap = shared_game_state.view_region_buffer;
        shared_game_state.view_region_buffer = mode_region_image;
        mode_region_image = image_to_swap;

        layout_region_squares = TEXT_LAYOUT_ALTERNATE_REGION_SQUARES;
        layout_run_limit = TEXT_LAYOUT_ALTERNATE_RUN_LIMIT;
        draw_layered_viewport_border();
    }
    return 0;
}
#endif
/* ===== End inlined source: textinit.c ===== */
#undef QMAJIK_PART

/* ===== End inlined source: textall.c ===== */
/* ===== Begin inlined source: graphbuf.c ===== */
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
/* ===== End inlined source: graphbuf.c ===== */
/* ===== Begin inlined source: picload.c ===== */
#include "qapi.h"
#include "display.h"
#include "gfxdata.h"
/* Packed picture-record loading recovered from MAJIK.EXE. */

/* In the umbrella TU the table overlays the glyph layer table five
   bytes into the tile-set name buffer (gfxinit.c). */
#define picture_records \
    ((qmajik_packed_bitmap near (*)[3])(tile_set_name + 5))
#define continue_picture_loading video_class

extern char far shared_message_buffer[];
#define picture_message_buffer shared_message_buffer

static char picture_extension[] = "pic";
static char unavailable_suffix[] = " is unavailable";
static char picture_memory_error[] = "no memory - see p. 37 of Guide.";

/*
 * Load the "<tile set>pic" file into the glyph layer table: for each
 * of seventy glyph kinds (SHAPE_KINDS 0x46) read up to three planes,
 * each a size word, width, height, and packed bits.  Running out of
 * size words ends the load; on video class 0 (CGA mono) only the
 * first plane of each kind is read.
 */
int load_packed_pictures(void)
{
    int handle;
    int size;
    int width;
    int height;
    register int plane;
    register int kind;

    sprintf(picture_message_buffer, picture_name_format,
            tile_set_name);
    strcat(picture_message_buffer, picture_extension);
    /* Turbo C open flags: O_RDWR|O_CREAT|O_BINARY, S_IREAD|S_IWRITE. */
    handle = open(picture_message_buffer,
                  QMAJIK_OPEN_BINARY_READ_WRITE_CREATE,
                  QMAJIK_FILE_READ_WRITE_PERMISSIONS);
    if (handle == -1) {
        settextstyle(0, 0, 0);
        strcat(picture_message_buffer,
               unavailable_suffix);
        outtextxy(1, 1, picture_message_buffer);
        read_key_code();
        closegraph();
        restorecrtmode();
        exit(0);
    }

    for (kind = 0; kind < 70; kind++) {
        for (plane = 0; plane < 3; plane++) {
            if (read(handle, &size, 2) == 0)
                goto done;
            picture_records[kind][plane].byte_count = size;
            if (size != 0) {
                read(handle, &width, 2);
                picture_records[kind][plane].width = width;
                read(handle, &height, 2);
                picture_records[kind][plane].height = height;
                if ((picture_records[kind][plane].bits =
                         farmalloc((long)size)) == 0) {
                    printf(picture_memory_error);
                    exit(1);
                }
                read(handle,
                     picture_records[kind][plane].bits,
                     size);
            }
            if (continue_picture_loading == 0)
                break;
        }
    }

done:
    close(handle);
    return 0;
}
/* ===== End inlined source: picload.c ===== */
/* ===== Begin inlined source: glyph.c ===== */
#include "qapi.h"
#include "display.h"
#include "gfxdata.h"
/* Three-plane packed glyph drawing recovered from MAJIK.EXE. */

enum packed_glyph_layout {
    PACKED_GLYPH_LAYER_BYTES = 10,
    PACKED_GLYPH_SCALAR_TAIL_BYTES = 8,
    PACKED_GLYPH_POINTER_TAIL_BYTES = 6,
    PACKED_GLYPH_PLANE_COUNT = 3,
    PACKED_GLYPH_KIND_COUNT = 256,
    PACKED_GLYPH_ENABLED_OFFSET = 5,
    PACKED_GLYPH_WIDTH_OFFSET = 7,
    PACKED_GLYPH_HEIGHT_OFFSET = 9,
    PACKED_GLYPH_BITS_OFFSET = 11,
    PACKED_GLYPH_BITS_PER_BYTE = 8,
    PACKED_GLYPH_MONO_VIDEO_CLASS = 0
};

#define PACKED_GLYPH_HIGH_BIT_MASK 0x80
#define PACKED_GLYPH_ODD_BYTE_MASK 0x01

/*
 * TU view of the glyph layer table (LAYER_TABLE, 0x51A79): three
 * ten-byte layers per glyph kind, anchored five bytes into the
 * tile-set name buffer in gfxinit.c.  Each slot struct picks one
 * word (or far pointer) out of a layer; rest_of_layer spans the
 * remainder of the ten-byte stride.  Layer fields: size at +0,
 * width at +2, height at +4, packed bits at +6.
 */
struct glyph_scalar_slot {
    int scalar;
    char rest_of_layer[PACKED_GLYPH_SCALAR_TAIL_BYTES];
};

struct glyph_pointer_slot {
    unsigned char far *bits;
    char rest_of_layer[PACKED_GLYPH_POINTER_TAIL_BYTES];
};

/* The per-character glyph remap (KIND_REMAP, 0x51964). */
#define glyph_kind_remap (graphics_character_map)
#define glyph_plane_colors ((int near *)(char near *)&glyph_primary_plane_colour)
#define glyph_enabled_slots \
    ((struct glyph_scalar_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_ENABLED_OFFSET))
#define glyph_width_slots \
    ((struct glyph_scalar_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_WIDTH_OFFSET))
#define glyph_height_slots \
    ((struct glyph_scalar_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_HEIGHT_OFFSET))
#define glyph_bits_slots \
    ((struct glyph_pointer_slot near (*)[PACKED_GLYPH_PLANE_COUNT]) \
         (tile_set_name + PACKED_GLYPH_BITS_OFFSET))
/* Video class zero (CGA mono) draws only the first glyph plane. */
#define glyph_display_mode video_class
#define GLYPH_ENABLED(glyph, plane) \
    (glyph_enabled_slots[(glyph)][(plane)].scalar)
#define GLYPH_WIDTH(glyph, plane) \
    (glyph_width_slots[(glyph)][(plane)].scalar)
#define GLYPH_HEIGHT(glyph, plane) \
    (glyph_height_slots[(glyph)][(plane)].scalar)
#define GLYPH_BITS(glyph, plane) \
    (glyph_bits_slots[(glyph)][(plane)].bits)

/*
 * Draw one glyph at (current_x, y).  The character is first remapped
 * through glyph_kind_remap; each enabled plane is a 1-bit-per-pixel image
 * whose rows are padded to a word boundary, drawn pixel by pixel in
 * the plane's colour.  On video class 0 the first drawn plane ends it.
 */
int draw_packed_glyph(current_x, y, glyph)
register int current_x;
int y;
unsigned char glyph;
{
    int row;
    int bit_index;
    int byte_count;
    int row_active;
    int start_x;
    int original_y;
    int width;
    int height;
    int color;
    unsigned char mask;
    unsigned char far *bits;
    register int plane;

    glyph = glyph_kind_remap[glyph];
    original_y = y;

    for (plane = 0; plane < PACKED_GLYPH_PLANE_COUNT; ++plane) {
        if (GLYPH_ENABLED(glyph, plane) != 0) {
            color = glyph_plane_colors[plane];
            width = GLYPH_WIDTH(glyph, plane);
            height = GLYPH_HEIGHT(glyph, plane);
            start_x = current_x;
            bits = GLYPH_BITS(glyph, plane);

            for (row = 0; row < height; ++row) {
                row_active = 1;
                byte_count = 0;
                while (row_active != 0) {
                    ++byte_count;
                    if (*bits != 0) {
                        mask = PACKED_GLYPH_HIGH_BIT_MASK;
                        for (bit_index = 0;
                             bit_index < PACKED_GLYPH_BITS_PER_BYTE;
                             ++bit_index) {
                            if ((*bits & mask) != 0)
                                putpixel(current_x, y, color);
                            ++current_x;
                            if (current_x >= width + start_x) {
                                current_x = start_x;
                                ++y;
                                row_active = 0;
                                if ((byte_count &
                                     PACKED_GLYPH_ODD_BYTE_MASK) != 0)
                                    ++bits;
                                break;
                            }
                            mask = mask >> 1;
                        }
                        ++bits;
                    } else {
                        ++bits;
                        current_x += PACKED_GLYPH_BITS_PER_BYTE;
                        if (current_x >= width + start_x) {
                            current_x = start_x;
                            ++y;
                            row_active = 0;
                            if ((byte_count &
                                 PACKED_GLYPH_ODD_BYTE_MASK) != 0)
                                ++bits;
                            break;
                        }
                    }
                }
            }
            y = original_y;
            if (glyph_display_mode == PACKED_GLYPH_MONO_VIDEO_CLASS)
                return 0;
        }
    }
    return 0;
}
/* ===== End inlined source: glyph.c ===== */
