#include "qapi.h"
#include "gstate.h"
/* Message-area helpers, dice, and record preparation recovered from MAJIK.EXE. */

enum message_display_layout {
    MESSAGE_DISPLAY_OPTION_PREFIX_BYTES = 12,
    MESSAGE_DISPLAY_SIZING_BYTES = 6,
    MESSAGE_PACE_CALIBRATION_BYTES = 4,
    MESSAGE_LAYER_COLOUR_COUNT = 3,
    MESSAGE_GLYPH_REMAP_COUNT = 256,
    MESSAGE_VIEW_FRAME_WORDS = 4,
    MESSAGE_TILE_NAME_PREFIX_BYTES = 5,
    MESSAGE_LAYER_TABLE_BYTES = 2100,
    MESSAGE_TILE_IMAGE_COUNT = 6,
    MESSAGE_CLEARED_COLOUR_WORD_BYTES = 2,
    MESSAGE_CLEARED_VERTICAL_WORD_BYTES = 4,
    MESSAGE_DGROUP_PREFIX_BYTES = 10,
    MESSAGE_DIRECTION_RING_BYTES = 40,
    MESSAGE_CORRIDOR_DIRECTION_COUNT = 10,
    MESSAGE_REFLECTION_DIRECTION_COUNT = 10,
    MESSAGE_TABLE_PREFIX_BYTES = 10,
    MESSAGE_CONTINUATION_BUFFER_BYTES = 90
};

enum message_data_offset {
    MESSAGE_WALL_TEXT_OFFSET = 76,
    MESSAGE_DOOR_TEXT_OFFSET = 99,
    MESSAGE_TRAP_TEXT_OFFSET = 119,
    MESSAGE_CELL_GROUP_ERROR_OFFSET = 136,
    MESSAGE_CELL_OBJECT_ERROR_OFFSET = 141,
    MESSAGE_MISC_GROUP_ERROR_OFFSET = 146
};

enum message_panel_rule {
    MESSAGE_PANEL_LINE_COUNT = 5,
    MESSAGE_PANEL_ROW_OFFSET = 1,
    MESSAGE_CHARACTER_HEIGHT_DIVISOR = 2,
    MESSAGE_LINE_TOP_PADDING = 5,
    MESSAGE_EARLY_SCROLL_LINE = 4,
    MESSAGE_NORMAL_SCROLL_LINE = 5,
    MESSAGE_COPY_IMAGE_MODE = 0,
    MESSAGE_SCROLL_BOTTOM_ADJUSTMENT = 2,
    MESSAGE_CGA_COLOUR_VIDEO_STYLE = 2,
    MESSAGE_CGA_WIDTH_SHIFT = 1,
    MESSAGE_WIPE_LENGTH_PADDING = 3,
    MESSAGE_STANDARD_RUN_LIMIT = 53,
    MESSAGE_EXPANDED_RUN_LIMIT = 62,
    MESSAGE_RUN_COLUMN_SCALE = 2,
    MESSAGE_MORE_KEY = ' '
};

enum prepared_record_word {
    PREPARED_RECORD_NEXT_OFFSET_WORD = 0,
    PREPARED_RECORD_NEXT_SEGMENT_WORD = 1,
    PREPARED_RECORD_PREVIOUS_OFFSET_WORD = 2,
    PREPARED_RECORD_PREVIOUS_SEGMENT_WORD = 3,
    PREPARED_RECORD_KIND_WORD = 4,
    PREPARED_RECORD_HANDLER_WORD = 5,
    PREPARED_RECORD_TAG_WORD = 7,
    PREPARED_RECORD_STRENGTH_WORD = 8,
    PREPARED_RECORD_MAGNITUDE_WORD = 9
};

enum message_utility_rule {
    RANDOM_RESULT_BASE = 1,
    CENTRED_ROLL_WIDTH_DIVISOR = 2,
    GROUP_FAILURE_EXIT_STATUS = 1
};

#define MESSAGE_PANEL_LIMIT_BACK_OFFSET 2405U

typedef int pool_record_word;

/*
 * Partial view of the display blocks anchored on the public video_class
 * (the video-class word at 0x522B1): the setup block at 0x51940 runs into
 * the presentation context at 0x522Bx (see recomp/NAMING-catalog.md s.12).
 * Only the fields this file reads are load-bearing; the rest is split out
 * by the verified layout so no offset moves.
 */
struct message_display_metrics {
    char display_option_prefix[MESSAGE_DISPLAY_OPTION_PREFIX_BYTES];
                                    /* setup options before line metrics */
    int line_limit;                /* +0x0c: characters per text line (0x5194C) */
    int panel_gap;                 /* +0x0e: CGA panel gap (0x5194E) */
    char display_sizing_state[MESSAGE_DISPLAY_SIZING_BYTES];
                                   /* +0x10: display sizing words */
    int scroll_early;              /* +0x16: non-zero scrolls the message area a line early (0x51956) */
    char pace_calibration_state[MESSAGE_PACE_CALIBRATION_BYTES];
                                    /* +0x18: timer calibration state */
    int machine_pace;              /* +0x1c: machine-speed class from timer calibration (0x5195C) */
    int layer_colours[MESSAGE_LAYER_COLOUR_COUNT];
                                   /* +0x1e: CGA layer colours */
    unsigned char kind_remap[MESSAGE_GLYPH_REMAP_COUNT];
                                   /* +0x24: per-kind glyph remap */
    char wipe_tile_pointer_bytes[QMAJIK_FAR_POINTER_BYTES];
                                   /* +0x124: wipe-tile pointer */
    int view_frame[MESSAGE_VIEW_FRAME_WORDS];
                                   /* +0x128: map-view rectangle */
    void far *loaded_picture;      /* +0x130: (0x51A70) */
    char tile_name_prefix[MESSAGE_TILE_NAME_PREFIX_BYTES];
                                   /* +0x134: tile-set name buffer */
    char layer_table[MESSAGE_LAYER_TABLE_BYTES];
                                   /* +0x139: glyph layer table */
    char region_buffer_pointer_bytes[QMAJIK_FAR_POINTER_BYTES];
                                   /* +0x96d: region-buffer pointer */
    int video_style;               /* +0x971: video class (0x522B1): 0 CGA mono, 1 EGA/VGA,
                                      2 CGA colour; style 2 doubles text width */
    void far *tile_images[MESSAGE_TILE_IMAGE_COUNT];
                                   /* +0x973: tile images */
    int step_across;               /* +0x98b: a square's pixel step across (0x522CB) */
    int region_squares;            /* +0x98d: squares per saved region (0x522CD) */
    char wipe_image_pointer_bytes[QMAJIK_FAR_POINTER_BYTES];
                                   /* +0x98f: wipe-image pointer */
    int message_x;                 /* +0x993: message-cell pixel step and left inset (0x522D3) */
    int char_width;                /* +0x995: width measured from "A", widened by one (0x522D5) */
    char cleared_colour_word_one[MESSAGE_CLEARED_COLOUR_WORD_BYTES];
                                   /* +0x997: setup-cleared colour word */
    int effect_glyph_colour;               /* +0x999: (0x522D9) */
    int deep_border_colour;              /* +0x99b: (0x522DB) */
    int text_color;                /* +0x99d: message text colour (0x522DD) */
    char cleared_word_after_text_colour[MESSAGE_CLEARED_COLOUR_WORD_BYTES];
                                   /* +0x99f: setup-cleared word */
    int inner_border_colour;             /* +0x9a1: (0x522E1) */
    int step_down;                 /* +0x9a3: a square's pixel step down (0x522E3) */
    char cleared_vertical_metric_words[MESSAGE_CLEARED_VERTICAL_WORD_BYTES];
                                   /* +0x9a5: setup-cleared metric words */
    int char_height;               /* +0x9a9: measured character height (0x522E9) */
    int run_limit;                 /* +0x9ab: cells per wipe run (0x522EB) */
};

/*
 * Partial view of the game-state block at DGROUP 0x40570 (see
 * recomp/NAMING.md): this file reads the view extents, the wipe tile and
 * region buffer, and the message-line counter.
 */

extern int video_class;
#define display_constants \
    (*(struct message_display_metrics far *) \
          ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define message_panel_limit \
    (*(int far *)((unsigned char far *)&video_class - \
                  MESSAGE_PANEL_LIMIT_BACK_OFFSET))

#ifndef __clang__
extern void putimage(int left, int top, void far *pattern, int border);
#endif
#ifndef __clang__
extern void getimage(int left, int top, int right, int bottom,
                         void far *pattern);
#endif
#ifndef __clang__
extern void moveto(int x, int y);
#endif
#ifndef __clang__
extern void draw_game_text(int color, char far *text);
#endif
#ifndef __clang__
extern int read_key_code(void);
#endif
#ifndef __clang__
extern int strlen(char far *text);
#endif
#ifndef __clang__
extern char far *strcpy(char far *destination, char far *source);
#endif
#ifndef __clang__
extern void play_sound_effect(qmajik_sound_effect mode);
#endif
#ifndef __clang__
extern int rand(void);
#endif
extern char far shared_message_buffer[];
#define group_error_buffer shared_message_buffer
#ifndef __clang__
extern void sprintf(char far *destination, char far *format,
                               char far *name);
#endif
#ifndef __clang__
extern void getch(void);
#endif
#ifndef __clang__
extern void exit(int status);
#endif

/*
 * The mapall module's data block, landed by the linker at 0x409F0: the
 * corridor sub-direction table sits at its head (catalog
 * CORRIDOR_DIRECTIONS), the last printed width at +0x14 (0x40A04
 * LAST_WIDTH), and the "noMa" table-full pointer at +0x22 (0x40A12
 * NO_MORE_ATTACH_SLOTS).
 */
struct map_message_state {
    int corridor_directions[MESSAGE_CORRIDOR_DIRECTION_COUNT];
                                   /* sweep direction per dug direction */
    int last_message_length;       /* how wide the last printed line came out (0x40A04) */
    char far *wall_message;        /* "You run into the wall!" */
    char far *door_closed_message; /* "The door is closed!" */
    char far *trap_message;        /* "A trap went off!" */
    char far *cell_group_error_message;        /* "noMa": no more attach slots (0x40A12) */
    char far *cell_object_group_error_message; /* "noMi" */
    char far *misc_group_error_message;        /* "noMm" */
    int reflection_template[MESSAGE_REFLECTION_DIRECTION_COUNT];
                                   /* border-reflection template */
    char message_table_prefix[MESSAGE_TABLE_PREFIX_BYTES];
                                   /* words before message texts */
};

#ifdef QMAJIK_NATIVE_DATA_MAP
#define wall_collision_text \
    ((char near *)&map_data_base + MESSAGE_WALL_TEXT_OFFSET)
#define closed_door_text \
    ((char near *)&map_data_base + MESSAGE_DOOR_TEXT_OFFSET)
#define triggered_trap_text \
    ((char near *)&map_data_base + MESSAGE_TRAP_TEXT_OFFSET)
#define cell_group_error_text \
    ((char near *)&map_data_base + MESSAGE_CELL_GROUP_ERROR_OFFSET)
#define cell_object_group_error_text \
    ((char near *)&map_data_base + MESSAGE_CELL_OBJECT_ERROR_OFFSET)
#define misc_group_error_text \
    ((char near *)&map_data_base + MESSAGE_MISC_GROUP_ERROR_OFFSET)
#define mapall_module_data \
    (*(struct map_message_state near *)&map_data_base)
#else
char wall_collision_text[] = "You run into the wall!";
char closed_door_text[] = "The door is closed!";
char triggered_trap_text[] = "A trap went off!";
char cell_group_error_text[] = "noMa";
char cell_object_group_error_text[] = "noMi";
char misc_group_error_text[] = "noMm";

struct map_message_state mapall_module_data = {
    {0, 2, 3, 6, 1, 5, 9, 4, 7, 8},
    0,
    wall_collision_text,
    closed_door_text,
    triggered_trap_text,
    cell_group_error_text,
    cell_object_group_error_text,
    misc_group_error_text,
    {5, 6, 9, 8, 3, 1, 7, 2, 1, 4},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};
#endif

/* Wipe all five message lines below the view with the wipe tile and
   rewind the message-line counter. */
int clear_message_area(void)
{
    register int row;
    register int column;

    for (row = 0; row < MESSAGE_PANEL_LINE_COUNT; ++row) {
        for (column = 0; column < display_constants.run_limit; ++column) {
            putimage(display_constants.message_x * column +
                           display_constants.message_x,
                           (shared_game_state.view_columns +
                            MESSAGE_PANEL_ROW_OFFSET) *
                               display_constants.char_height +
                           (display_constants.char_height /
                                MESSAGE_CHARACTER_HEIGHT_DIVISOR +
                            MESSAGE_LINE_TOP_PADDING) * row,
                       shared_game_state.view_run_image,
                       MESSAGE_COPY_IMAGE_MODE);
        }
    }
    shared_game_state.message_line = 0;
    return 0;
}

/* Make room for another message (MAJIK+0x0757E): on the early-scroll
   style, hold "<spacebar for more>" until spacebar dismisses it and wipe
   the whole area; otherwise lift the lower lines up one with a
   saved-region blit and wipe the freed line. */
int scroll_message_area(void)
{
    register int column;
    register int length;

    if (display_constants.scroll_early != 0) {
        do {
            moveto(
                display_constants.message_x,
                (shared_game_state.view_columns + MESSAGE_PANEL_ROW_OFFSET) *
                        display_constants.step_down +
                    (display_constants.char_height /
                         MESSAGE_CHARACTER_HEIGHT_DIVISOR +
                     MESSAGE_LINE_TOP_PADDING) * MESSAGE_EARLY_SCROLL_LINE);
            draw_game_text(display_constants.text_color,
                              "<spacebar for more>");
        } while (read_key_code() != MESSAGE_MORE_KEY);
        clear_message_area();
    } else {
        --shared_game_state.message_line;
        getimage(0,
                     display_constants.char_height /
                             MESSAGE_CHARACTER_HEIGHT_DIVISOR +
                         (shared_game_state.view_columns +
                          MESSAGE_PANEL_ROW_OFFSET) *
                             display_constants.step_down +
                             MESSAGE_LINE_TOP_PADDING,
                     display_constants.step_across *
                         display_constants.region_squares,
                         (shared_game_state.view_columns +
                          MESSAGE_PANEL_ROW_OFFSET) *
                             display_constants.step_down +
                         (display_constants.char_height /
                              MESSAGE_CHARACTER_HEIGHT_DIVISOR +
                          MESSAGE_LINE_TOP_PADDING) *
                             MESSAGE_PANEL_LINE_COUNT -
                         MESSAGE_SCROLL_BOTTOM_ADJUSTMENT,
                     shared_game_state.view_region_buffer);
        putimage(0,
                   (shared_game_state.view_columns +
                    MESSAGE_PANEL_ROW_OFFSET) *
                       display_constants.step_down,
                   shared_game_state.view_region_buffer,
                   MESSAGE_COPY_IMAGE_MODE);
        length = mapall_module_data.last_message_length;
        if (display_constants.video_style == MESSAGE_CGA_COLOUR_VIDEO_STYLE)
            length = length << MESSAGE_CGA_WIDTH_SHIFT;
        for (column = 0;
             column < length + MESSAGE_WIPE_LENGTH_PADDING;
             ++column) {
            putimage(display_constants.message_x * column +
                           display_constants.message_x,
                       (shared_game_state.view_columns +
                        MESSAGE_PANEL_ROW_OFFSET) *
                               display_constants.step_down +
                           (display_constants.char_height /
                                MESSAGE_CHARACTER_HEIGHT_DIVISOR +
                            MESSAGE_LINE_TOP_PADDING) *
                               MESSAGE_EARLY_SCROLL_LINE,
                       shared_game_state.view_run_image,
                       MESSAGE_COPY_IMAGE_MODE);
        }
    }
    return 0;
}

/* Run the wipe tile across a panel line from the given cell to the run
   limit (MAJIK+0x0774E; the shims' draw_image_run). The 53-column
   style widens the run to 62 past the panel limit. */
int draw_image_run(int column, int row)
{
    register int index;
    register int limit;

    limit = display_constants.run_limit;
    if (shared_game_state.view_rows <= column &&
        display_constants.run_limit == MESSAGE_STANDARD_RUN_LIMIT)
        limit = MESSAGE_EXPANDED_RUN_LIMIT;
    for (index = 0;
         column * MESSAGE_RUN_COLUMN_SCALE + index < limit;
         ++index) {
        putimage(display_constants.step_across * column +
                       display_constants.message_x +
                       display_constants.message_x * index,
                   (display_constants.char_height /
                        MESSAGE_CHARACTER_HEIGHT_DIVISOR +
                    MESSAGE_LINE_TOP_PADDING) * row,
                   shared_game_state.view_run_image,
                   MESSAGE_COPY_IMAGE_MODE);
    }
    return 0;
}

/* Print one message line (MAJIK+0x077EB; the shims' show_message). A
   line at or past the character limit is broken at the last space and
   the tail printed as its own line; the area scrolls when full - at
   line 4 on the early-scroll style, at line 5 otherwise. */
int write_message_line(char far *text)
{
    register int index;
    char continuation[MESSAGE_CONTINUATION_BUFFER_BYTES];

    continuation[0] = '\0';
    if (strlen(text) >= message_panel_limit) {
        for (index = message_panel_limit; index > 0; --index) {
            if (text[index] == ' ') {
                continuation[0] = '\0';
                strcpy(continuation, text + index);
                text[index] = '\0';
                break;
            }
        }
    }
    if (display_constants.scroll_early != 0) {
        if (shared_game_state.message_line == MESSAGE_EARLY_SCROLL_LINE)
            scroll_message_area();
    } else if (shared_game_state.message_line == MESSAGE_NORMAL_SCROLL_LINE) {
        scroll_message_area();
    }
    moveto(
        display_constants.message_x,
        (shared_game_state.view_columns + MESSAGE_PANEL_ROW_OFFSET) *
                display_constants.step_down +
            (display_constants.char_height /
                 MESSAGE_CHARACTER_HEIGHT_DIVISOR +
             MESSAGE_LINE_TOP_PADDING) *
                shared_game_state.message_line);
    draw_game_text(display_constants.text_color, text);
    ++shared_game_state.message_line;
    mapall_module_data.last_message_length = strlen(text);
    if (mapall_module_data.last_message_length >= message_panel_limit)
        mapall_module_data.last_message_length = message_panel_limit - 1;
    if (continuation[0] == '\0')
        return 0;
    if (display_constants.scroll_early != 0) {
        if (shared_game_state.message_line == MESSAGE_EARLY_SCROLL_LINE)
            scroll_message_area();
    } else if (shared_game_state.message_line == MESSAGE_NORMAL_SCROLL_LINE) {
        scroll_message_area();
    }
    moveto(
        display_constants.message_x,
        (shared_game_state.view_columns + MESSAGE_PANEL_ROW_OFFSET) *
                display_constants.step_down +
            (display_constants.char_height /
                 MESSAGE_CHARACTER_HEIGHT_DIVISOR +
             MESSAGE_LINE_TOP_PADDING) *
                shared_game_state.message_line);
    draw_game_text(display_constants.text_color, continuation);
    ++shared_game_state.message_line;
    mapall_module_data.last_message_length = strlen(continuation);
    return 0;
}

/* Beep (sound effect 5) and show "You run into the wall!". */
int show_wall_collision_message(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
    write_message_line(mapall_module_data.wall_message);
    return 0;
}

/* Beep (sound effect 5) and show "The door is closed!". */
int show_closed_door_message(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
    write_message_line(mapall_module_data.door_closed_message);
    return 0;
}

/* Show "A trap went off!", silently. */
int show_triggered_trap_message(void)
{
    write_message_line(mapall_module_data.trap_message);
    return 0;
}

/* Play sound effect 1 and report a cursed, irremovable item; answers 1
   where the other messages answer 0. */
int show_cursed_item_message(void)
{
    play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
    write_message_line("it's cursed and can't be removed");
    return 1;
}

/* The die roll everything draws from (MAJIK+0x07A53): 1..upper, and an
   upper of nought answers 1. */
int random_below(int upper)
{
    long random_sample;

    if (upper == 0)
        return RANDOM_RESULT_BASE;
    random_sample = rand();
    return (int)(random_sample % upper) + RANDOM_RESULT_BASE;
}

/* A roll of the given width centred on base (MAJIK+0x07A8D). */
int centred_roll(int base, int width)
{
    return random_below(width) + base -
           width / CENTRED_ROLL_WIDTH_DIVISOR;
}

/* Prepare a pool record (MAJIK+0x07AB3): fill the header words - kind
   at +0x08, strength at +0x10, magnitude at +0x12, tag at +0x0e,
   handler at +0x0a - and clear both chain links. */
int prepare_record(pool_record_word far *record, int kind, int strength,
                     int magnitude, int tag, int handler)
{
    record[PREPARED_RECORD_KIND_WORD] = kind;
    record[PREPARED_RECORD_STRENGTH_WORD] = strength;
    record[PREPARED_RECORD_MAGNITUDE_WORD] = magnitude;
    record[PREPARED_RECORD_TAG_WORD] = tag;
    record[PREPARED_RECORD_HANDLER_WORD] = handler;
    record[PREPARED_RECORD_NEXT_SEGMENT_WORD] = 0;
    record[PREPARED_RECORD_NEXT_OFFSET_WORD] = 0;
    record[PREPARED_RECORD_PREVIOUS_SEGMENT_WORD] = 0;
    record[PREPARED_RECORD_PREVIOUS_OFFSET_WORD] = 0;
    return 0;
}

/* The give-up path: print "PNC!-<marker>" through the shared buffer,
   wait for a key, and exit. */
int report_cell_group_failure(char far *name)
{
    sprintf(group_error_buffer, "PNC!-%s", name);
    write_message_line(group_error_buffer);
    getch();
    exit(GROUP_FAILURE_EXIT_STATUS);
    return 0;
}
