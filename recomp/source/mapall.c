#define QMAJIK_TURBO_CALL_HEADER "mapcall.h"
#include "qconst.h"
#include "gstate.h"
/*
 * Original map-generation translation unit, recovered from MAJIK.EXE.
 *
 * The fragments below share struct tags (map_cell, map_row,
 * shared_map_state_record), so each include renames them with a
 * fragment prefix first; the function-name defines bind each fragment's
 * link-time helper names to the publics this TU provides. Alias names
 * on the left of the defines are fixed by the fragments' manifests.
 */

/* ===== Begin inlined source: MAPRDATA.C ===== */
/* Relocation-aware map runtime data recovered from MAJIK.EXE. */
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
#include "maprdata.h"
map_runtime_data_layout map_runtime_data = {
    {
        0x00, 0x00, 0x02, 0x00, 0x03, 0x00, 0x06, 0x00, 0x01, 0x00, 0x05, 0x00, 0x09, 0x00, 0x04, 0x00,
        0x07, 0x00, 0x08, 0x00, 0x00, 0x00,
    },
    (void far *)map_wall_collision_text,
    (void far *)map_closed_door_text,
    (void far *)map_triggered_trap_text,
    (void far *)map_cell_group_error_text,
    (void far *)map_cell_object_group_error_text,
    (void far *)map_misc_group_error_text,
};
/* ===== End inlined source: MAPRDATA.C ===== */

/* ===== Begin inlined source: msgutil.c ===== */
#include "qapi.h"
#include "maprdata.h"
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

extern char far shared_message_buffer[];
#define group_error_buffer shared_message_buffer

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

#define mapall_module_data \
    (*(struct map_message_state near *)&map_runtime_data)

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
int show_wall_collision_message(qmajik_actor far *unused_actor,
                                long unused_movement_mode)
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
int show_cursed_item_message(int unused_context, int unused_code)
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
/* ===== End inlined source: msgutil.c ===== */

#define pathgen_random random_below
/* ===== Begin inlined source: pathgen.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Randomized terrain path generation recovered from MAJIK.EXE. */


/*
 * Partial view of the game-state block at DGROUP 0x40570 (see
 * recomp/NAMING.md). The step tables are carved as nine-entry views;
 * direction 9 reads the tenth word just past each.
 */


/* Dig a corridor from start to target, stepping one square at a time
   along the longer remaining axis (the mapall TU's
   carve_bresenham_corridor). Carving - marking each square occupied
   (kind 2) - only begins once the path first crosses a walled square
   (kind 3). Doors (place_door, the placer at 1511:000D) go
   on the first axis-flanked square, on one flanked walled square in
   door_rarity, and on the last flanked square when the path meets
   stop_kind and ends early. One walk in twenty also throws two sparks
   (d9 direction, 5 rerolled) beside every carved step. */
int generate_terrain_path(int start_row, int start_column,
                          int target_row, int target_column,
                          int stop_kind)
{
    int row_difference;
    int column_difference;
    int door_rarity;
    int throws_sparks;
    int direction;
    int flanked_row;
    int flanked_column;
    int spark_index;
    int carving;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    if (position_in_bounds(row, column) == 0 ||
        position_in_bounds(target_row, target_column) == 0)
        return 0;

    throws_sparks = 0;
    carving = 0;
    if (pathgen_random(20) < 2)
        throws_sparks = 1;

    /* Doors thin out with depth: one in 200/400/2000 below levels
       10/20/beyond, the same banding the vein walker uses. */
    if (shared_game_state.dungeon_level < 10)
        door_rarity = 200;
    else if (shared_game_state.dungeon_level < 20)
        door_rarity = 400;
    else
        door_rarity = 2000;

    row_difference = target_row - row;
    column_difference = target_column - column;
    flanked_row = 0;
    flanked_column = 0;
    while (row_difference != 0 || column_difference != 0) {
        if (map_has_opposite_open_neighbors(row, column) != 0 && carving != 0) {
            if (flanked_row == 0 && flanked_column == 0)
                place_door(row, column, shared_game_state.dungeon_level);
            flanked_row = row;
            flanked_column = column;
        }

        if (carving != 0 && stop_kind != 0 &&
            shared_game_state.grid[row][column].terrain == stop_kind) {
            place_door(flanked_row, flanked_column,
                              shared_game_state.dungeon_level);
            return 0;
        }

        if (carving == 0 && shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
            carving = 1;

        if (carving != 0 && pathgen_random(door_rarity) < 2 &&
            shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED &&
            map_has_opposite_open_neighbors(row, column) != 0)
            place_door(row, column, shared_game_state.dungeon_level);

        if (carving != 0)
            mark_square(row, column, shared_game_state.dungeon_level);

        if (throws_sparks != 0 && carving != 0) {
            spark_index = 0;
            while (spark_index < 2) {
                do {
                    direction = pathgen_random(9);
                } while (direction == QMAJIK_DIRECTION_CENTER);
                while (position_in_bounds(
                           row + shared_game_state.row_steps[direction],
                           column + shared_game_state.column_steps[direction]) == 0) {
                    do {
                        direction = pathgen_random(9);
                    } while (direction == QMAJIK_DIRECTION_CENTER);
                }
                reset_square(
                    row + shared_game_state.row_steps[direction],
                    column + shared_game_state.column_steps[direction],
                    shared_game_state.dungeon_level);
                spark_index++;
            }
        }

        if (column_difference == 0 ||
            (row_difference * 2) / column_difference != 0)
            row += row_difference / __abs__(row_difference);
        if (row_difference == 0 ||
            (column_difference * 2) / row_difference != 0)
            column += column_difference / __abs__(column_difference);
        row_difference = target_row - row;
        column_difference = target_column - column;
    }
    return 0;
}
/* ===== End inlined source: pathgen.c ===== */
#undef pathgen_random

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MAP_GENERATION
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#define map_cell leaf_map_cell
#define map_row leaf_map_row
/* ===== Begin inlined source: mapleaf.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Terrain-screen and map-grid leaf routines recovered from MAJIK.EXE. */
#include "mapleaf.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Blank every drawn cell and mark it changed, forcing a full redraw. */
int clear_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            terrain_grid[row].cells[column].glyph = ' ';
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
        }
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Mark every drawn cell changed without blanking it. */
int mark_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* True when both vertical or both horizontal neighbours of a square
   are kind 3 or kind 8. */
int map_has_opposite_open_neighbors(int row, int column)
{
    int state;

    return (((state = map_grid[row + 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row - 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL)) ||
           (((state = map_grid[row].cells[column + 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row].cells[column - 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL));
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Rewrite every kind-6 (plain) square to kind 2. */
int normalize_map_state_six(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_PLAIN)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
        }
    }
    return 0;
}

/* Rewrite every kind-8 square inside the map border to kind 3. */
int normalize_inner_map_state_eight(void)
{
    int row;
    int column;

    for (row = 1; row < QMAJIK_LAST_MAP_ROW; ++row) {
        for (column = 1; column < QMAJIK_LAST_MAP_COLUMN; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_WALL)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
        }
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
/* True when the full three-by-three neighbourhood is walled terrain. */
int map_neighborhood_is_walled(int row, int column)
{
    int row_offset;
    int column_offset;

    for (row_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
         row_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++row_offset) {
        for (column_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
             column_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++column_offset) {
            if (map_grid[row + row_offset].cells[column + column_offset].terrain !=
                QMAJIK_TERRAIN_WALLED)
                return 0;
        }
    }
    return 1;
}
#endif
/* ===== End inlined source: mapleaf.c ===== */
#undef map_grid
#undef map_row
#undef map_cell
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#define map_cell carve_map_cell
#define map_row carve_map_row
#define shared_map_state_record carve_shared_map_state_record
/* ===== Begin inlined source: mapcarve.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Random rectangular map carve recovered from MAJIK.EXE. */


/* Carve a rectangular room around a point (MAJIK+0x07F04; the mapall
   TU's carve_random_room): each edge spreads by its own d7+2, clamped
   to the map, and every square inside is reset to plain. Answers
   whether any square was already marked (kind 2). A depth roll (d30
   under the dungeon level) turns on pillar scatter: one inner square in
   ten is written carved (kind 8) instead, which the closing passes turn
   into a wall standing in the room. */
int carve_random_map_rectangle(int center_row, int center_column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_occupied;
    int scatter_pillars;
    register int row;
    register int column;

    if (rand() % 30 < shared_game_state.dungeon_level)
        scatter_pillars = 1;
    else
        scatter_pillars = 0;
    maximum_row = rand() % 7 + center_row + 2;
    maximum_row = maximum_row >= 98 ? 98 : maximum_row;
    minimum_row = center_row - 2 - rand() % 7;
    minimum_row = minimum_row <= 0 ? 1 : minimum_row;
    maximum_column = rand() % 7 + center_column + 2;
    maximum_column = maximum_column >= 48 ? 48 : maximum_column;
    minimum_column = center_column - 2 - rand() % 7;
    minimum_column = minimum_column <= 0 ? 1 : minimum_column;

    found_occupied = 0;
    for (row = minimum_row; row <= maximum_row; ++row) {
        for (column = minimum_column; column <= maximum_column; ++column) {
            if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                found_occupied = 1;
            reset_square(row, column, 0);
            if (scatter_pillars == 1 &&
                row > minimum_row && row < maximum_row &&
                column > minimum_column && column < maximum_column &&
                rand() % 10 < 1)
                set_square_kind(row, column, 8, 0);
        }
    }
    return found_occupied;
}
/* ===== End inlined source: mapcarve.c ===== */
#undef shared_map_state
#undef shared_map_state_record
#undef map_row
#undef map_cell

/* ===== Begin inlined source: circle.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Wide circular blast (usually four to nine squares) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */


/* Blast a circle around a point (MAJIK+0x08063; the shims'
   blast_wide_circle, the mapall TU's carve_circular_room). The reach is
   four to nine squares, or ten to nineteen one time in twenty. One
   quadrant is walked and mirrored into four - the same squared distance
   decides all four sides - resetting every square inside to plain;
   already-marked squares (kind 2) set the answer without stopping the
   pass. The scatter block at the end is dead in the original: the loop
   indices have already passed the radius when its guard is read, so it
   can never run - but the density roll before the loops still moves the
   shared generator on, which is why it is kept. */
int blast_wide_circle(int center_row, int center_column)
{
    int radius;
    int would_scatter;
    int hit_something;
    register int row_delta;
    register int column_delta;

    if (rand() % QMAJIK_CIRCLE_COMMON_ROLL_FACES <
            QMAJIK_CIRCLE_COMMON_ROLL_UNDER)
        radius = rand() % QMAJIK_CIRCLE_COMMON_RADIUS_FACES +
            QMAJIK_CIRCLE_COMMON_RADIUS_BASE;
    else
        radius = rand() % QMAJIK_CIRCLE_RARE_RADIUS_FACES +
            QMAJIK_CIRCLE_RARE_RADIUS_BASE;
    hit_something = 0;
    if (rand() % QMAJIK_CIRCLE_DENSITY_ROLL_FACES <
            shared_game_state.dungeon_level)
        would_scatter = 1;
    else
        would_scatter = 0;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                          [center_column + column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                          [center_column + column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                          [center_column - column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                          [center_column - column_delta].terrain ==
                        QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    /* Dead in the original: row_delta and column_delta have passed the
       radius by the time this guard is read. */
    if (would_scatter == 1 && row_delta < radius &&
        column_delta < radius) {
        if (position_in_bounds(center_row + row_delta,
                                  center_column + column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row + row_delta,
                                 center_column + column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
        if (position_in_bounds(center_row - row_delta,
                                  center_column + column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row - row_delta,
                                 center_column + column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
        if (position_in_bounds(center_row + row_delta,
                                  center_column - column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row + row_delta,
                                 center_column - column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
        if (position_in_bounds(center_row - row_delta,
                                  center_column - column_delta) &&
            rand() % QMAJIK_CIRCLE_DEAD_SCATTER_FACES <
                QMAJIK_CIRCLE_DEAD_SCATTER_UNDER)
            set_square_kind(center_row - row_delta,
                                 center_column - column_delta,
                                 QMAJIK_TERRAIN_WALL, 0);
    }
    return hit_something;
}
/* ===== End inlined source: circle.c ===== */
/* ===== Begin inlined source: radial.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Two-pass circular blast (flash ring around a carved core) recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
typedef struct qmajik_map_cell radial_row[QMAJIK_MAP_COLUMNS];

#define radial_map \
    (*(radial_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Blast a circle around a point (MAJIK+0x083A2; the shims'
   blast_circle, the mapall TU's carve_disk_with_pillars). Two passes
   over two radii, each walking one quadrant and mirroring it into four
   in a fixed order - every mirrored square draws, so the order is part
   of the seed sequence. The first pass (radius d5+4, bound inclusive)
   resets every square inside to plain, noting already-marked squares
   (kind 2). The second rolls a smaller radius within the first less
   three - falling back to one rather than dividing by zero - and
   rewrites that inner circle carved (kind 8, bound exclusive: the two
   passes really do disagree, as the original does). What is seen is
   always at least as wide as what is rewritten. */
int blast_circle(int center_row, int center_column)
{
    int radius;
    int hit_something;
    register int row_delta;
    register int column_delta;

    radius = rand() % 5 + 4;
    hit_something = 0;
    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0; column_delta <= radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column + column_delta].terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column + column_delta].terrain ==
                              QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                          center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row + row_delta]
                                  [center_column - column_delta].terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                          center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta)) {
                    if (radial_map[center_row - row_delta]
                                  [center_column - column_delta].terrain ==
                              QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                          center_column - column_delta, 0);
                }
            }
        }
    }

    if (radius - 3 <= 0)
        radius = 1;
    else
        radius = rand() % (radius - 3) + 1;

    for (row_delta = 0; row_delta < radius; ++row_delta) {
        for (column_delta = 0; column_delta < radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                          center_column + column_delta))
                    set_square_kind(center_row + row_delta,
                                         center_column + column_delta, 8, 0);
                if (position_in_bounds(center_row - row_delta,
                                          center_column + column_delta))
                    set_square_kind(center_row - row_delta,
                                         center_column + column_delta, 8, 0);
                if (position_in_bounds(center_row + row_delta,
                                          center_column - column_delta))
                    set_square_kind(center_row + row_delta,
                                         center_column - column_delta, 8, 0);
                if (position_in_bounds(center_row - row_delta,
                                          center_column - column_delta))
                    set_square_kind(center_row - row_delta,
                                         center_column - column_delta, 8, 0);
            }
        }
    }
    return hit_something;
}
/* ===== End inlined source: radial.c ===== */
#define map_cell clear_area_map_cell
#define map_row clear_area_map_row
/* ===== Begin inlined source: clearea.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Randomized map-area clearing and refill recovered from MAJIK.EXE. */

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. The map_cell/map_row tags are renamed per-fragment by
   mapall.c's clear_area_* defines. */
#define map_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

/* Carve a room around a point (MAJIK+0x0869B; the shims' carve_room,
   the mapall TU's carve_rect_room_with_block). Three passes whose draw
   order is what makes a seed reproduce a dungeon: the widest extent -
   four separate d6+2 draws, one per edge - is reset to plain, noting
   any square already marked (kind 2); each edge then shrinks back by
   its own roll; and what is left is filled carved (kind 8). The area
   cleared is therefore always at least as large as the area carved. */
int carve_room(int row, int column)
{
    int minimum_row;
    int maximum_row;
    int minimum_column;
    int maximum_column;
    int found_occupied;
    register int scan_row;
    register int scan_column;

    maximum_row = rand() % 6 + row + 2;
    minimum_row = row - 2 - rand() % 6;
    maximum_column = rand() % 6 + column + 2;
    minimum_column = column - 2 - rand() % 6;
    found_occupied = 0;

    for (scan_row = minimum_row; scan_row <= maximum_row; ++scan_row) {
        for (scan_column = minimum_column;
             scan_column <= maximum_column; ++scan_column) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (map_grid[scan_row].cells[scan_column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                    found_occupied = 1;
                reset_square(scan_row, scan_column, 0);
            }
        }
    }

    maximum_row = maximum_row - random_below(maximum_row - row) - 1;
    minimum_row = row - random_below(row - minimum_row) + 1;
    maximum_column = random_below(maximum_column - column) + column - 1;
    minimum_column = column - random_below(column - minimum_column) + 1;

    for (scan_row = minimum_row; scan_row <= maximum_row; ++scan_row) {
        for (scan_column = minimum_column;
             scan_column <= maximum_column; ++scan_column) {
            if (position_in_bounds(scan_row, scan_column) != 0)
                set_square_kind(scan_row, scan_column, 8, 0);
        }
    }
    return found_occupied;
}
/* ===== End inlined source: clearea.c ===== */
#undef map_grid
#undef map_row
#undef map_cell
#define ellipse_random_below random_below
/* ===== Begin inlined source: ellipse.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Close circular blast (three to six squares) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */


/* Blast a small circle around a point (MAJIK+0x087E9; the shims'
   blast_close_circle, the mapall TU's carve_small_circular_room).
   Reach is d4+3; one quadrant is walked and mirrored into four,
   resetting every square inside to plain and noting already-marked
   squares (kind 2). The spread only stretches the column loop's bound -
   the squared-distance test still cuts at the radius, so the shape
   stays a circle - and, like the density roll, is otherwise only read
   by the scatter block at the end, which is dead in the original: its
   guard is read after the loop indices have passed their bounds. Both
   rolls still move the shared generator on, which is why they are
   kept. */
int blast_close_circle(int center_row, int center_column)
{
    int radius;
    int would_scatter;
    int spread;
    int hit_something;
    register int row_delta;
    register int column_delta;

    radius = rand() % 4 + 3;
    hit_something = 0;
    if (rand() % 30 < shared_game_state.dungeon_level)
        would_scatter = 1;
    else
        would_scatter = 0;
    spread = ellipse_random_below(3) + 2;

    for (row_delta = 0; row_delta <= radius; ++row_delta) {
        for (column_delta = 0;
             column_delta <= spread * radius; ++column_delta) {
            if (row_delta * row_delta + column_delta * column_delta <=
                radius * radius) {
                if (position_in_bounds(center_row + row_delta,
                                           center_column + column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                            [center_column + column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                           center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                           center_column + column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                            [center_column + column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                           center_column + column_delta, 0);
                }
                if (position_in_bounds(center_row + row_delta,
                                           center_column - column_delta)) {
                    if (shared_game_state.grid[center_row + row_delta]
                                            [center_column - column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row + row_delta,
                                           center_column - column_delta, 0);
                }
                if (position_in_bounds(center_row - row_delta,
                                           center_column - column_delta)) {
                    if (shared_game_state.grid[center_row - row_delta]
                                            [center_column - column_delta]
                                                .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    reset_square(center_row - row_delta,
                                           center_column - column_delta, 0);
                }
            }
        }
    }

    /* Dead in the original: both loop indices have passed their bounds
       by the time this guard is read. */
    if (would_scatter == 1 && row_delta < radius &&
        column_delta < spread * radius) {
        if (position_in_bounds(center_row + row_delta,
                                   center_column + column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row + row_delta,
                                  center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                   center_column + column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row - row_delta,
                                  center_column + column_delta, 8, 0);
        if (position_in_bounds(center_row + row_delta,
                                   center_column - column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row + row_delta,
                                  center_column - column_delta, 8, 0);
        if (position_in_bounds(center_row - row_delta,
                                   center_column - column_delta) &&
            rand() % 10 < 1)
            set_square_kind(center_row - row_delta,
                                  center_column - column_delta, 8, 0);
    }
    return hit_something;
}
/* ===== End inlined source: ellipse.c ===== */
#undef ellipse_random_below
/* ===== Begin inlined source: mapfeat.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Four-armed corridor room with a hoard recovered from MAJIK.EXE. */

/* One entry of the direction ring at DGROUP+0x38 (0x405A8): next names
   another direction; stepping next-of-next turns a quarter of the way
   around, which is how the four arms land at right angles. */
struct direction_link {
    int next;
    int spare; /* undetermined second word of a ring entry */
};

#define direction_links \
    ((struct direction_link far *)(QMAJIK_GAME_DATA_BASE + 56U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Dig four corridors out of a point at right angles and drop a hoard
   there (the mapall TU's carve_radial_wedges_and_scatter). The reach is
   d5+5 and the first direction a d9 with the middle rerolled; each
   further arm is the ring's next-of-next. The hoard (drop_hoard,
   the dropper at 1511:172C) is level/20+1 pieces made at level+2.
   Answers whether any arm met something already marked. */
int place_surrounding_map_features(int row, int column)
{
    int hit_something;
    int reach;
    register int direction;
    register int arm;

    hit_something = 0;
    reach = random_below(5) + 5;
    while ((direction = random_below(9)) == 5)
        ;

    for (arm = 0; arm < 4; ++arm) {
        if (dig_corridor(row, column, direction, reach) != 0)
            hit_something = 1;
        direction = direction_links[direction_links[direction].next].next;
    }
    drop_hoard(current_level + 2,
                                  current_level / 20 + 1,
                                  row, column);
    return hit_something;
}
/* ===== End inlined source: mapfeat.c ===== */
/* ===== Begin inlined source: wedge.c ===== */
#include "qapi.h"
#include "maprdata.h"
#include "gstate.h"
/* Bending corridor digger (segment sweeps that shrink as they go) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the digger uses the step tables, the grid pointer
   and the dungeon level. */

/* The corridor sub-direction table (0x409F0, the head of the mapall
   module's data): the direction each segment sweeps for a given digging
   direction. */
#define corridor_sweep_directions (*(int near (*)[10])((unsigned char near *)&map_runtime_data))


/* Dig a corridor (MAJIK+0x08BCA; the shims' dig_corridor, the mapall
   TU's carve_directional_wedge). Direction and size are optional: a
   direction of nought is rolled from eighteen faces halved, and a size
   of nought rolls the segment reach and the segment count separately
   (d10+10 each); a given size fixes them at twice the size and the
   size. Segment origins step in the asked direction while each segment
   sweeps in the sub-direction the table gives, two squares shorter per
   segment - which is what makes the dig bend. Squares already marked
   (kind 2) set the answer and are left alone; everything else along the
   way is reset to plain. */
int dig_corridor(int row, int column, int direction, int size)
{
    int segment;
    int segment_reach;
    int segment_count;
    int sweep_direction;
    int origin_row;
    int origin_column;
    int remaining;
    int hit_something;
    register int scan_row;
    register int scan_column;

    hit_something = 0;
    if (direction == 0)
        direction = random_below(18) / 2;
    origin_row = row;
    origin_column = column;
    if (size != 0) {
        segment_reach = size * 2;
        segment_count = size;
    } else {
        segment_reach = random_below(10) + 10;
        segment_count = random_below(10) + 10;
    }
    sweep_direction = corridor_sweep_directions[direction];

    if (position_in_bounds(row, column) != 0) {
        if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED)
            hit_something = 1;
        if (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED)
            reset_square(row, column, shared_game_state.dungeon_level);
    }

    segment = 0;
    while (segment < segment_count) {
        remaining = segment_reach - segment * 2;
        scan_row = shared_game_state.row_steps[sweep_direction] + origin_row;
        scan_column =
            shared_game_state.column_steps[sweep_direction] + origin_column;
        while ((remaining -= 2) > 0) {
            if (position_in_bounds(scan_row, scan_column) != 0) {
                if (shared_game_state.grid[scan_row][scan_column].terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (shared_game_state.grid[scan_row][scan_column].terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(scan_row, scan_column,
                                     shared_game_state.dungeon_level);
            }
            scan_row = shared_game_state.row_steps[sweep_direction] + scan_row;
            scan_column =
                shared_game_state.column_steps[sweep_direction] + scan_column;
        }
        origin_row = shared_game_state.row_steps[direction] + origin_row;
        origin_column = shared_game_state.column_steps[direction] + origin_column;
        if (position_in_bounds(origin_row, origin_column) == 0)
            break;
        segment++;
    }
    return hit_something;
}
/* ===== End inlined source: wedge.c ===== */
#define random_scatter_below random_below
/* ===== Begin inlined source: cellscat.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Star-shaped blast with sparks recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): the blast uses the step tables, the grid pointer
   and the dungeon level. */


/* Blast the squares around a point (MAJIK+0x08DE5; the shims'
   blast_around, the mapall TU's carve_spoke_room). The shape is rolled:
   the three-by-three core always goes - and is reset without a bounds
   check, exactly as the original does it - then one coin decides
   whether the blast runs out along the axes or the diagonals (an X or a
   cross, never both), over a reach of d5+4. A second coin has every
   in-bounds square throw two sparks into neighbouring squares (d9
   direction, the middle rerolled; a spark that would land off the map
   is rerolled rather than dropped). Already-marked squares (kind 2)
   set the answer without being rewritten. */
int blast_around(int center_row, int center_column)
{
    int spark_index;
    int hit_something;
    int radius;
    int along_the_axes;
    int throws_sparks;
    int direction;
    register int row_delta;
    register int column_delta;

    if (random_scatter_below(QMAJIK_STAR_SHAPE_ROLL_FACES) <
            QMAJIK_STAR_AXES_ROLL_UNDER)
        along_the_axes = 0;
    else
        along_the_axes = 1;
    if (random_scatter_below(QMAJIK_STAR_SHAPE_ROLL_FACES) <
            QMAJIK_STAR_SPARK_ROLL_UNDER)
        throws_sparks = 0;
    else
        throws_sparks = 1;

    hit_something = 0;
    radius = random_scatter_below(QMAJIK_STAR_RADIUS_ROLL_FACES) +
        QMAJIK_STAR_RADIUS_BASE;
    for (row_delta = radius * -1; row_delta < radius; ++row_delta) {
        for (column_delta = radius * -1;
             column_delta < radius; ++column_delta) {
            if (column_delta < QMAJIK_STAR_CORE_LIMIT &&
                column_delta > -QMAJIK_STAR_CORE_LIMIT &&
                row_delta < QMAJIK_STAR_CORE_LIMIT &&
                row_delta > -QMAJIK_STAR_CORE_LIMIT) {
                if (shared_game_state
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (shared_game_state
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(row_delta + center_row,
                                      column_delta + center_column,
                                      shared_game_state.dungeon_level);
            }

            if (position_in_bounds(row_delta + center_row,
                                           column_delta + center_column) == 0)
                continue;

            if (along_the_axes == 0) {
                if (__abs__(row_delta) == __abs__(column_delta)) {
                    if (shared_game_state
                            .grid[row_delta + center_row]
                                 [column_delta + center_column]
                            .terrain == QMAJIK_TERRAIN_OCCUPIED)
                        hit_something = 1;
                    if (shared_game_state
                            .grid[row_delta + center_row]
                                 [column_delta + center_column]
                            .terrain != QMAJIK_TERRAIN_OCCUPIED)
                        reset_square(row_delta + center_row,
                                          column_delta + center_column,
                                          shared_game_state.dungeon_level);
                }
            } else if (row_delta == 0 || column_delta == 0) {
                if (shared_game_state
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain == QMAJIK_TERRAIN_OCCUPIED)
                    hit_something = 1;
                if (shared_game_state
                        .grid[row_delta + center_row]
                             [column_delta + center_column]
                        .terrain != QMAJIK_TERRAIN_OCCUPIED)
                    reset_square(row_delta + center_row,
                                      column_delta + center_column,
                                      shared_game_state.dungeon_level);
            }

            if (throws_sparks != 0) {
                for (spark_index = 0;
                     spark_index < QMAJIK_STAR_SPARKS_PER_SQUARE;
                     ++spark_index) {
                    do {
                        direction = random_scatter_below(
                            QMAJIK_STAR_DIRECTION_ROLL_FACES);
                    } while (direction == QMAJIK_DIRECTION_CENTER);
                    while (position_in_bounds(
                               center_row + row_delta +
                                   shared_game_state.row_steps[direction],
                               center_column + column_delta +
                                   shared_game_state.column_steps[direction]) ==
                           0) {
                        do {
                            direction = random_scatter_below(
                                QMAJIK_STAR_DIRECTION_ROLL_FACES);
                        } while (direction == QMAJIK_DIRECTION_CENTER);
                    }
                    reset_square(
                        center_row + row_delta +
                            shared_game_state.row_steps[direction],
                        center_column + column_delta +
                            shared_game_state.column_steps[direction],
                        shared_game_state.dungeon_level);
                }
            }
        }
    }
    return hit_something;
}
/* ===== End inlined source: cellscat.c ===== */
#undef random_scatter_below

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#define mapwalk_random_below random_below
/* ===== Begin inlined source: mapwalk.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Random directional terrain walks (corridor mazes and veins) recovered from MAJIK.EXE. */

#include "mapwalk.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Carve a bouncing corridor maze (MAJIK+0x093B0; the generator's style
   one). From (1,25) it walks runs of d20/level+1 steps, marking each
   square occupied (kind 2) and burying a find (place_door,
   the placer at 1511:000D) one step in 100/200/6000 by depth. Hitting
   the border ends the run and advances the bounce direction through the
   reflection table; after each run the walk alternates between that
   bounce direction and a fresh roll. */
int generate_expanding_map_paths(void)
{
    int step_budget;
    int steps_taken;
    int run_step;
    int direction;
    int run_length;
    int new_column;
    int new_row;
    int bounce_direction;
    int use_bounce;
    int reflection_table[QMAJIK_DIRECTION_TABLE_ENTRIES] = {
        QMAJIK_DIRECTION_CENTER,
        QMAJIK_DIRECTION_EAST,
        QMAJIK_DIRECTION_NORTHEAST,
        QMAJIK_DIRECTION_NORTH,
        QMAJIK_DIRECTION_SOUTHEAST,
        QMAJIK_DIRECTION_SOUTHWEST,
        QMAJIK_DIRECTION_NORTHWEST,
        QMAJIK_DIRECTION_SOUTH,
        QMAJIK_DIRECTION_SOUTHWEST,
        QMAJIK_DIRECTION_WEST
    };
    int find_rarity;
    register int column;
    register int row;

    step_budget = shared_game_state.dungeon_level *
                  QMAJIK_PATH_STEPS_PER_LEVEL + QMAJIK_PATH_BASE_STEPS;
    row = QMAJIK_PATH_START_ROW;
    column = QMAJIK_PATH_START_COLUMN;
    if (column > 0 && column < QMAJIK_MAP_COLUMNS)
        mark_square(row, column, 0);
    direction = (mapwalk_random_below(QMAJIK_PATH_INITIAL_DIR_LIMIT) %
                 QMAJIK_VEIN_ALL_DIRECTIONS) *
                QMAJIK_VEIN_ALL_DIRECTIONS;
    run_length = mapwalk_random_below(QMAJIK_PATH_RUN_ROLL_LIMIT) /
                 shared_game_state.dungeon_level + 1;
    bounce_direction = QMAJIK_DIRECTION_EAST;
    use_bounce = 1;
    steps_taken = 0;

    while (steps_taken < step_budget) {
        for (run_step = 0;
             run_step < run_length;
             run_step++) {
            new_column = shared_game_state.column_steps[direction] + column;
            new_row = shared_game_state.row_steps[direction] + row;

            if (new_column == 0 || new_column == QMAJIK_LAST_MAP_COLUMN ||
                new_row == 0 || new_row == QMAJIK_LAST_MAP_ROW) {
                bounce_direction = reflection_table[bounce_direction];
                break;
            }

            column = new_column;
            row = new_row;
            if (column > 0 && column < QMAJIK_MAP_COLUMNS &&
                row > 0 && row < QMAJIK_MAP_ROWS) {
                if (shared_game_state.dungeon_level <
                        QMAJIK_SHALLOW_FIND_LEVEL_LIMIT)
                    find_rarity = QMAJIK_SHALLOW_FIND_RARITY;
                else if (shared_game_state.dungeon_level <
                             QMAJIK_MIDDLE_FIND_LEVEL_LIMIT)
                    find_rarity = QMAJIK_MIDDLE_FIND_RARITY;
                else
                    find_rarity = QMAJIK_DEEP_FIND_RARITY;

                if (mapwalk_random_below(find_rarity) <
                        QMAJIK_FIND_ROLL_SUCCESS_COUNT &&
                    shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN)
                    place_door(row, column,
                                           shared_game_state.dungeon_level);
                mark_square(row, column, 0);
            }
            steps_taken++;
        }

        if (use_bounce) {
            use_bounce = 0;
            direction = bounce_direction;
        } else {
            use_bounce = 1;
            direction = mapwalk_random_below(QMAJIK_PATH_RANDOM_DIR_LIMIT) %
                        QMAJIK_DIRECTION_ROLL_FACES;
        }
        run_length = mapwalk_random_below(QMAJIK_PATH_RUN_ROLL_LIMIT) /
                     shared_game_state.dungeon_level + 1;
        steps_taken++;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Trace a vein (MAJIK+0x09073; the shims' trace_veins): a self-avoiding
   walk from the grid's centre (50,25) marking squares occupied until
   the budget - level*50+100 unless a count was asked - runs out. Each
   step is probed first (matching_cell_near_step, 0x0C5B3): a blocked step
   marks nothing, re-rolls the direction in the caller's style, and
   still counts. Every seventeenth blocked step in total drops the
   walker onto a random marked square whose floor slot is empty, burying
   a find there when the count was defaulted. A taken step marks the
   square, rolls the level's find rarity (100/200/6000) to bury a find,
   and re-aims three draws in ten. Styles: 1 rook-wise (even
   directions), 2 bishop-wise (odd, middle rerolled), 3 any of the nine
   (middle rerolled). */
int trace_veins(qmajik_map_walk_style style, int requested_marks)
{
    int column;
    int blocked_steps;
    int done;
    int steps;
    int marks_budget;
    int find_rarity;
    register int direction;
    register int row;

    if (requested_marks != 0)
        marks_budget = requested_marks;
    else
        marks_budget = shared_game_state.dungeon_level *
                       QMAJIK_VEIN_STEPS_PER_LEVEL +
                       QMAJIK_VEIN_BASE_STEPS;
    steps = 0;
    blocked_steps = 0;
    row = QMAJIK_VEIN_START_ROW;
    column = QMAJIK_VEIN_START_COLUMN;

    switch (style) {
    case QMAJIK_VEIN_ROOK_DIRECTIONS:
        direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) * 2 + 2;
        break;
    case QMAJIK_VEIN_BISHOP_DIRECTIONS:
        do {
        } while ((direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                              2 + 1) == QMAJIK_DIRECTION_CENTER);
        break;
    case QMAJIK_VEIN_ALL_DIRECTIONS:
        do {
        } while ((direction = rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                 QMAJIK_DIRECTION_CENTER);
        break;
    }

    done = 0;
    while (done == 0) {
        if (matching_cell_near_step(
                row + shared_game_state.row_steps[direction],
                column + shared_game_state.column_steps[direction],
                direction, QMAJIK_TERRAIN_OCCUPIED) == 1) {
            switch (style) {
            case QMAJIK_VEIN_ROOK_DIRECTIONS:
                direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) * 2 + 2;
                break;
            case QMAJIK_VEIN_BISHOP_DIRECTIONS:
                do {
                } while ((direction =
                              (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                              2 + 1) == QMAJIK_DIRECTION_CENTER);
                break;
            case QMAJIK_VEIN_ALL_DIRECTIONS:
                do {
                } while ((direction =
                              rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                         QMAJIK_DIRECTION_CENTER);
                break;
            }

            blocked_steps++;
            if (blocked_steps > QMAJIK_VEIN_RELOCATION_AFTER) {
                blocked_steps = 0;
                do {
                    do {
                        row = rand() % QMAJIK_VEIN_RELOCATION_ROWS +
                              QMAJIK_VEIN_RELOCATION_INSET;
                        column = rand() % QMAJIK_VEIN_RELOCATION_COLUMNS +
                                 QMAJIK_VEIN_RELOCATION_INSET;
                    } while (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED);
                } while (mapwalk_object_heads[
                             shared_game_state.grid[row][column].floor_list] !=
                         0);

                /* The plain-square guard cannot fail: the drop just
                   required the square to be marked (kind 2). Kept
                   because the original reads it. */
                if (requested_marks == 0 &&
                    shared_game_state.grid[row][column].terrain !=
                        QMAJIK_TERRAIN_PLAIN)
                    place_door(row, column,
                                           shared_game_state.dungeon_level);
            }
        } else {
            row = shared_game_state.row_steps[direction] + row;
            column = shared_game_state.column_steps[direction] + column;
            mark_square(row, column, shared_game_state.dungeon_level);

            if (shared_game_state.dungeon_level <
                    QMAJIK_SHALLOW_FIND_LEVEL_LIMIT)
                find_rarity = QMAJIK_SHALLOW_FIND_RARITY;
            else if (shared_game_state.dungeon_level <
                         QMAJIK_MIDDLE_FIND_LEVEL_LIMIT)
                find_rarity = QMAJIK_MIDDLE_FIND_RARITY;
            else
                find_rarity = QMAJIK_DEEP_FIND_RARITY;
            /* Another guard that cannot fail - the square was just
               marked - read and kept all the same. */
            if (mapwalk_random_below(find_rarity) <
                    QMAJIK_FIND_ROLL_SUCCESS_COUNT &&
                shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN)
                place_door(row, column, shared_game_state.dungeon_level);

            if (rand() % QMAJIK_VEIN_TURN_ROLL_FACES <=
                    QMAJIK_VEIN_TURN_ROLL_MAXIMUM) {
                switch (style) {
                case QMAJIK_VEIN_ROOK_DIRECTIONS:
                    direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                                2 + 2;
                    break;
                case QMAJIK_VEIN_BISHOP_DIRECTIONS:
                    do {
                    } while ((direction =
                                  (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                                  2 + 1) == QMAJIK_DIRECTION_CENTER);
                    break;
                case QMAJIK_VEIN_ALL_DIRECTIONS:
                    do {
                    } while ((direction =
                                  rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                             QMAJIK_DIRECTION_CENTER);
                    break;
                }
            }
        }

        steps++;
        if (steps == marks_budget)
            done = 1;
    }
    return 0;
}
#endif
/* ===== End inlined source: mapwalk.c ===== */
#undef mapwalk_random_below
#undef QMAJIK_PART

#define QMAJIK_PART QMAJIK_PART_PRIMARY
#define mapwalk_random_below random_below
/* ===== Begin inlined source: mapwalk.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Random directional terrain walks (corridor mazes and veins) recovered from MAJIK.EXE. */

#include "mapwalk.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Carve a bouncing corridor maze (MAJIK+0x093B0; the generator's style
   one). From (1,25) it walks runs of d20/level+1 steps, marking each
   square occupied (kind 2) and burying a find (place_door,
   the placer at 1511:000D) one step in 100/200/6000 by depth. Hitting
   the border ends the run and advances the bounce direction through the
   reflection table; after each run the walk alternates between that
   bounce direction and a fresh roll. */
int generate_expanding_map_paths(void)
{
    int step_budget;
    int steps_taken;
    int run_step;
    int direction;
    int run_length;
    int new_column;
    int new_row;
    int bounce_direction;
    int use_bounce;
    int reflection_table[QMAJIK_DIRECTION_TABLE_ENTRIES] = {
        QMAJIK_DIRECTION_CENTER,
        QMAJIK_DIRECTION_EAST,
        QMAJIK_DIRECTION_NORTHEAST,
        QMAJIK_DIRECTION_NORTH,
        QMAJIK_DIRECTION_SOUTHEAST,
        QMAJIK_DIRECTION_SOUTHWEST,
        QMAJIK_DIRECTION_NORTHWEST,
        QMAJIK_DIRECTION_SOUTH,
        QMAJIK_DIRECTION_SOUTHWEST,
        QMAJIK_DIRECTION_WEST
    };
    int find_rarity;
    register int column;
    register int row;

    step_budget = shared_game_state.dungeon_level *
                  QMAJIK_PATH_STEPS_PER_LEVEL + QMAJIK_PATH_BASE_STEPS;
    row = QMAJIK_PATH_START_ROW;
    column = QMAJIK_PATH_START_COLUMN;
    if (column > 0 && column < QMAJIK_MAP_COLUMNS)
        mark_square(row, column, 0);
    direction = (mapwalk_random_below(QMAJIK_PATH_INITIAL_DIR_LIMIT) %
                 QMAJIK_VEIN_ALL_DIRECTIONS) *
                QMAJIK_VEIN_ALL_DIRECTIONS;
    run_length = mapwalk_random_below(QMAJIK_PATH_RUN_ROLL_LIMIT) /
                 shared_game_state.dungeon_level + 1;
    bounce_direction = QMAJIK_DIRECTION_EAST;
    use_bounce = 1;
    steps_taken = 0;

    while (steps_taken < step_budget) {
        for (run_step = 0;
             run_step < run_length;
             run_step++) {
            new_column = shared_game_state.column_steps[direction] + column;
            new_row = shared_game_state.row_steps[direction] + row;

            if (new_column == 0 || new_column == QMAJIK_LAST_MAP_COLUMN ||
                new_row == 0 || new_row == QMAJIK_LAST_MAP_ROW) {
                bounce_direction = reflection_table[bounce_direction];
                break;
            }

            column = new_column;
            row = new_row;
            if (column > 0 && column < QMAJIK_MAP_COLUMNS &&
                row > 0 && row < QMAJIK_MAP_ROWS) {
                if (shared_game_state.dungeon_level <
                        QMAJIK_SHALLOW_FIND_LEVEL_LIMIT)
                    find_rarity = QMAJIK_SHALLOW_FIND_RARITY;
                else if (shared_game_state.dungeon_level <
                             QMAJIK_MIDDLE_FIND_LEVEL_LIMIT)
                    find_rarity = QMAJIK_MIDDLE_FIND_RARITY;
                else
                    find_rarity = QMAJIK_DEEP_FIND_RARITY;

                if (mapwalk_random_below(find_rarity) <
                        QMAJIK_FIND_ROLL_SUCCESS_COUNT &&
                    shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN)
                    place_door(row, column,
                                           shared_game_state.dungeon_level);
                mark_square(row, column, 0);
            }
            steps_taken++;
        }

        if (use_bounce) {
            use_bounce = 0;
            direction = bounce_direction;
        } else {
            use_bounce = 1;
            direction = mapwalk_random_below(QMAJIK_PATH_RANDOM_DIR_LIMIT) %
                        QMAJIK_DIRECTION_ROLL_FACES;
        }
        run_length = mapwalk_random_below(QMAJIK_PATH_RUN_ROLL_LIMIT) /
                     shared_game_state.dungeon_level + 1;
        steps_taken++;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Trace a vein (MAJIK+0x09073; the shims' trace_veins): a self-avoiding
   walk from the grid's centre (50,25) marking squares occupied until
   the budget - level*50+100 unless a count was asked - runs out. Each
   step is probed first (matching_cell_near_step, 0x0C5B3): a blocked step
   marks nothing, re-rolls the direction in the caller's style, and
   still counts. Every seventeenth blocked step in total drops the
   walker onto a random marked square whose floor slot is empty, burying
   a find there when the count was defaulted. A taken step marks the
   square, rolls the level's find rarity (100/200/6000) to bury a find,
   and re-aims three draws in ten. Styles: 1 rook-wise (even
   directions), 2 bishop-wise (odd, middle rerolled), 3 any of the nine
   (middle rerolled). */
int trace_veins(qmajik_map_walk_style style, int requested_marks)
{
    int column;
    int blocked_steps;
    int done;
    int steps;
    int marks_budget;
    int find_rarity;
    register int direction;
    register int row;

    if (requested_marks != 0)
        marks_budget = requested_marks;
    else
        marks_budget = shared_game_state.dungeon_level *
                       QMAJIK_VEIN_STEPS_PER_LEVEL +
                       QMAJIK_VEIN_BASE_STEPS;
    steps = 0;
    blocked_steps = 0;
    row = QMAJIK_VEIN_START_ROW;
    column = QMAJIK_VEIN_START_COLUMN;

    switch (style) {
    case QMAJIK_VEIN_ROOK_DIRECTIONS:
        direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) * 2 + 2;
        break;
    case QMAJIK_VEIN_BISHOP_DIRECTIONS:
        do {
        } while ((direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                              2 + 1) == QMAJIK_DIRECTION_CENTER);
        break;
    case QMAJIK_VEIN_ALL_DIRECTIONS:
        do {
        } while ((direction = rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                 QMAJIK_DIRECTION_CENTER);
        break;
    }

    done = 0;
    while (done == 0) {
        if (matching_cell_near_step(
                row + shared_game_state.row_steps[direction],
                column + shared_game_state.column_steps[direction],
                direction, QMAJIK_TERRAIN_OCCUPIED) == 1) {
            switch (style) {
            case QMAJIK_VEIN_ROOK_DIRECTIONS:
                direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) * 2 + 2;
                break;
            case QMAJIK_VEIN_BISHOP_DIRECTIONS:
                do {
                } while ((direction =
                              (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                              2 + 1) == QMAJIK_DIRECTION_CENTER);
                break;
            case QMAJIK_VEIN_ALL_DIRECTIONS:
                do {
                } while ((direction =
                              rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                         QMAJIK_DIRECTION_CENTER);
                break;
            }

            blocked_steps++;
            if (blocked_steps > QMAJIK_VEIN_RELOCATION_AFTER) {
                blocked_steps = 0;
                do {
                    do {
                        row = rand() % QMAJIK_VEIN_RELOCATION_ROWS +
                              QMAJIK_VEIN_RELOCATION_INSET;
                        column = rand() % QMAJIK_VEIN_RELOCATION_COLUMNS +
                                 QMAJIK_VEIN_RELOCATION_INSET;
                    } while (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED);
                } while (mapwalk_object_heads[
                             shared_game_state.grid[row][column].floor_list] !=
                         0);

                /* The plain-square guard cannot fail: the drop just
                   required the square to be marked (kind 2). Kept
                   because the original reads it. */
                if (requested_marks == 0 &&
                    shared_game_state.grid[row][column].terrain !=
                        QMAJIK_TERRAIN_PLAIN)
                    place_door(row, column,
                                           shared_game_state.dungeon_level);
            }
        } else {
            row = shared_game_state.row_steps[direction] + row;
            column = shared_game_state.column_steps[direction] + column;
            mark_square(row, column, shared_game_state.dungeon_level);

            if (shared_game_state.dungeon_level <
                    QMAJIK_SHALLOW_FIND_LEVEL_LIMIT)
                find_rarity = QMAJIK_SHALLOW_FIND_RARITY;
            else if (shared_game_state.dungeon_level <
                         QMAJIK_MIDDLE_FIND_LEVEL_LIMIT)
                find_rarity = QMAJIK_MIDDLE_FIND_RARITY;
            else
                find_rarity = QMAJIK_DEEP_FIND_RARITY;
            /* Another guard that cannot fail - the square was just
               marked - read and kept all the same. */
            if (mapwalk_random_below(find_rarity) <
                    QMAJIK_FIND_ROLL_SUCCESS_COUNT &&
                shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN)
                place_door(row, column, shared_game_state.dungeon_level);

            if (rand() % QMAJIK_VEIN_TURN_ROLL_FACES <=
                    QMAJIK_VEIN_TURN_ROLL_MAXIMUM) {
                switch (style) {
                case QMAJIK_VEIN_ROOK_DIRECTIONS:
                    direction = (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                                2 + 2;
                    break;
                case QMAJIK_VEIN_BISHOP_DIRECTIONS:
                    do {
                    } while ((direction =
                                  (rand() % QMAJIK_VEIN_DIRECTION_CHOICES) *
                                  2 + 1) == QMAJIK_DIRECTION_CENTER);
                    break;
                case QMAJIK_VEIN_ALL_DIRECTIONS:
                    do {
                    } while ((direction =
                                  rand() % QMAJIK_DIRECTION_ROLL_FACES + 1) ==
                             QMAJIK_DIRECTION_CENTER);
                    break;
                }
            }
        }

        steps++;
        if (steps == marks_budget)
            done = 1;
    }
    return 0;
}
#endif
/* ===== End inlined source: mapwalk.c ===== */
#undef mapwalk_random_below
#undef QMAJIK_PART

/* ===== Begin inlined source: MAPTEXT.C ===== */
/* Map messages in their original data-segment order. */
#include "maprdata.h"
map_message_data_layout map_message_data = {
    {
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    },
};

char map_wall_collision_text[] = "You run into the wall!";
char map_closed_door_text[] = "The door is closed!";
char map_triggered_trap_text[] = "A trap went off!";
char map_cell_group_error_text[] = "noMa";
char map_cell_object_group_error_text[] = "noMi";
char map_misc_group_error_text[] = "noMm";
/* ===== End inlined source: MAPTEXT.C ===== */

#define shared_map_state_record free_shared_map_state_record
#define map_cell free_map_cell
#define map_row free_map_row
/* ===== Begin inlined source: gridfree.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Whole-map razing pass (release every square's records) recovered from MAJIK.EXE. */

/* floor_list_table is the linker's anchor for the list-table region
   at 0x40ACA: +0 the floor lists, +4 the creature lists (0x40ACE), +8
   the record/room lists (0x40AD2). */
extern unsigned char floor_list_table;
#define first_object_table \
    (*(void far * far * far *)&floor_list_table)
#define second_object_table \
    (*(void far * far * far *)(&floor_list_table + 8U))
#define third_object_table \
    (*(void far * far * far *)(&floor_list_table + 4U))

/* Raze the map (MAJIK+0x095AB; the shims' raze_the_map, the mapall TU's
   initialize_map_grid): write the walled kind (3) over every square and
   release whatever hangs off it - the floor chain, the room-slot record
   chain, and the creature entry, each through its own list table - then
   let rebuild_related_references settle what pointed at them. */
int raze_the_map(void)
{
    register int row;
    register int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
            if (first_object_table[
                    shared_game_state.grid[row][column].floor_list] != 0)
                remove_cell_object(row, column);
            if (second_object_table[
                    shared_game_state.grid[row][column].record_list] != 0)
                remove_map_cell_link(row, column);
            if (third_object_table[
                    shared_game_state.grid[row][column].creature] != 0)
                remove_creature_at(row, column);
        }
    }
    rebuild_related_references();
    return 0;
}
/* ===== End inlined source: gridfree.c ===== */
#undef shared_map_state
#undef map_row
#undef map_cell
#undef shared_map_state_record

#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: gridinit.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Whole-grid flooding and border walling recovered from MAJIK.EXE. */

#include "gridinit.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Flood the whole 100x50 grid open: mark_square marks every square
   occupied floor (kind 2); its extra argument is ignored by the
   callee. */
int clear_all_cells(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            mark_square(row, column, 0);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Wall the border (MAJIK+0x097C6; the shims' wall_the_border, the
   mapall TU's set_map_border_walls): write the carved-wall kind (8)
   along all four edges. The dungeon level rides along as an extra
   argument the callee ignores. */
int wall_the_border(void)
{
    register int index;

    for (index = 0; index < 100; ++index) {
        set_square_kind(index, 0, 8, current_level);
        set_square_kind(index, QMAJIK_LAST_MAP_COLUMN,
                        QMAJIK_TERRAIN_WALL, current_level);
    }
    for (index = 0; index < 50; ++index) {
        set_square_kind(0, index, 8, current_level);
        set_square_kind(QMAJIK_LAST_MAP_ROW, index,
                        QMAJIK_TERRAIN_WALL, current_level);
    }
    return 0;
}
#endif
/* ===== End inlined source: gridinit.c ===== */
#undef QMAJIK_PART

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MAP_GENERATION
#define QMAJIK_PART QMAJIK_PART_SECONDARY
#define map_cell leaf_map_cell
#define map_row leaf_map_row
#define map_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* ===== Begin inlined source: mapleaf.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Terrain-screen and map-grid leaf routines recovered from MAJIK.EXE. */
#include "mapleaf.h"

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Blank every drawn cell and mark it changed, forcing a full redraw. */
int clear_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            terrain_grid[row].cells[column].glyph = ' ';
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
        }
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Mark every drawn cell changed without blanking it. */
int mark_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* True when both vertical or both horizontal neighbours of a square
   are kind 3 or kind 8. */
int map_has_opposite_open_neighbors(int row, int column)
{
    int state;

    return (((state = map_grid[row + 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row - 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL)) ||
           (((state = map_grid[row].cells[column + 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row].cells[column - 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL));
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Rewrite every kind-6 (plain) square to kind 2. */
int normalize_map_state_six(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_PLAIN)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
        }
    }
    return 0;
}

/* Rewrite every kind-8 square inside the map border to kind 3. */
int normalize_inner_map_state_eight(void)
{
    int row;
    int column;

    for (row = 1; row < QMAJIK_LAST_MAP_ROW; ++row) {
        for (column = 1; column < QMAJIK_LAST_MAP_COLUMN; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_WALL)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
        }
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
/* True when the full three-by-three neighbourhood is walled terrain. */
int map_neighborhood_is_walled(int row, int column)
{
    int row_offset;
    int column_offset;

    for (row_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
         row_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++row_offset) {
        for (column_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
             column_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++column_offset) {
            if (map_grid[row + row_offset].cells[column + column_offset].terrain !=
                QMAJIK_TERRAIN_WALLED)
                return 0;
        }
    }
    return 1;
}
#endif
/* ===== End inlined source: mapleaf.c ===== */
#undef map_grid
#undef map_row
#undef map_cell
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: gridinit.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Whole-grid flooding and border walling recovered from MAJIK.EXE. */

#include "gridinit.h"

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Flood the whole 100x50 grid open: mark_square marks every square
   occupied floor (kind 2); its extra argument is ignored by the
   callee. */
int clear_all_cells(void)
{
    register int row;
    register int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            mark_square(row, column, 0);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Wall the border (MAJIK+0x097C6; the shims' wall_the_border, the
   mapall TU's set_map_border_walls): write the carved-wall kind (8)
   along all four edges. The dungeon level rides along as an extra
   argument the callee ignores. */
int wall_the_border(void)
{
    register int index;

    for (index = 0; index < 100; ++index) {
        set_square_kind(index, 0, 8, current_level);
        set_square_kind(index, QMAJIK_LAST_MAP_COLUMN,
                        QMAJIK_TERRAIN_WALL, current_level);
    }
    for (index = 0; index < 50; ++index) {
        set_square_kind(0, index, 8, current_level);
        set_square_kind(QMAJIK_LAST_MAP_ROW, index,
                        QMAJIK_TERRAIN_WALL, current_level);
    }
    return 0;
}
#endif
/* ===== End inlined source: gridinit.c ===== */
#undef QMAJIK_PART

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MAP_GENERATION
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

#define position_is_open position_in_bounds
#define fatal_error report_cell_group_failure
/* ===== Begin inlined source: roomloot.c ===== */
#include "qapi.h"
#include "maprdata.h"
#include "gstate.h"
#include "qconst.h"
/* Enclosure room stocked with seven made things, recovered from MAJIK.EXE. */

typedef qmajik_item room_loot_item;

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the dungeon level is read here. The
   spawn_shared_state tag is shared with another recovered unit. */


/* "bds1": a leftover debug marker the give-up path prints. */
#define invalid_spawn_position ((char near *)&map_runtime_data + 212)

/* Build a walled enclosure room and stock it with seven made things
   (the mapall TU's carve_room_and_populate, the generator's shape nine
   past level seven). The centre must be in bounds or the give-up path
   runs. One d7 picks what the room holds - class 6, class 5, or class 1
   with a fixed kind (14, 0, or 8; the maker chooses when it is -1) -
   and seven of it are made at the dungeon level by the maker
   (manufacture_item: class, kind, variant, level, and two choices
   left to it), flagged as shop stock, and set down on open
   squares rolled within four rows and three columns of the centre. */
int stock_enclosure_room(row, column)
int row;
int column;
{
    int room_result_or_item_index;
    int candidate_row;
    int candidate_column;
    room_loot_item far *loot_item;
    register int item_class;
    register int item_kind;

    if (position_is_open(row, column) == 0)
        fatal_error(invalid_spawn_position);
    room_result_or_item_index = wall_enclosure(row, column, 0);
    create_level_cell_entity(row, column);

    /* The rolls four and five share one branch: kind < 5 || kind < 6
       is the original's redundant test, kept as written. */
    item_class = random_below(QMAJIK_ENCLOSURE_CONTENT_ROLL_FACES);
    item_kind = QMAJIK_RANDOM_CHOICE;
    if (item_class < QMAJIK_ENCLOSURE_FIRST_ROLL_LIMIT)
        item_class = QMAJIK_ENCLOSURE_FIRST_ITEM_CLASS;
    else if (item_class < QMAJIK_ENCLOSURE_SECOND_ROLL_LIMIT)
        item_class = QMAJIK_ENCLOSURE_SECOND_ITEM_CLASS;
    else if (item_class < QMAJIK_ENCLOSURE_THIRD_ROLL_LIMIT)
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
    else if (item_class < QMAJIK_ENCLOSURE_FOURTH_ROLL_LIMIT ||
             item_class < QMAJIK_ENCLOSURE_FIFTH_ROLL_LIMIT) {
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
        item_kind = QMAJIK_ENCLOSURE_FIRST_FIXED_KIND;
    } else if (item_class < QMAJIK_ENCLOSURE_SIXTH_ROLL_LIMIT) {
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
        item_kind = QMAJIK_ENCLOSURE_SECOND_FIXED_KIND;
    } else if (item_class < QMAJIK_ENCLOSURE_SEVENTH_ROLL_LIMIT) {
        item_class = QMAJIK_ENCLOSURE_FIXED_ITEM_CLASS;
        item_kind = QMAJIK_ENCLOSURE_THIRD_FIXED_KIND;
    }

    for (room_result_or_item_index = 0;
         room_result_or_item_index < QMAJIK_ENCLOSURE_ITEM_COUNT;
         ++room_result_or_item_index) {
        loot_item = manufacture_item(item_class, item_kind,
                                     QMAJIK_RANDOM_CHOICE,
                                     shared_game_state.dungeon_level,
                                     QMAJIK_RANDOM_CHOICE,
                                     QMAJIK_RANDOM_CHOICE);
        if (loot_item != 0) {
            loot_item->flags |= QMAJIK_ITEM_SHOP_STOCK;
            candidate_row =
                (QMAJIK_ENCLOSURE_ROW_RADIUS -
                 random_below(QMAJIK_ENCLOSURE_ROW_ROLL_FACES)) + row;
            candidate_column =
                (column + QMAJIK_ENCLOSURE_COLUMN_RADIUS) -
                random_below(QMAJIK_ENCLOSURE_COLUMN_ROLL_FACES);
            while (position_is_open(candidate_row,
                                    candidate_column) == 0) {
                candidate_row =
                    (QMAJIK_ENCLOSURE_ROW_RADIUS -
                     random_below(QMAJIK_ENCLOSURE_ROW_ROLL_FACES)) + row;
                candidate_column =
                    (QMAJIK_ENCLOSURE_COLUMN_RADIUS -
                     random_below(QMAJIK_ENCLOSURE_COLUMN_ROLL_FACES)) +
                    column;
            }
            place_on_map(candidate_row, candidate_column, loot_item);
        }
    }
    return 0;
}
/* ===== End inlined source: roomloot.c ===== */
#undef fatal_error
#undef position_is_open

#define shared_map_state_record area_shared_map_state_record
#define map_cell area_map_cell
#define map_row area_map_row
/* ===== Begin inlined source: maparea.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Walled enclosure builder (eleven-by-eleven ring) recovered from MAJIK.EXE. */


/* Wall an eleven-by-eleven enclosure around a point (MAJIK+0x099E4; the
   shims' wall_enclosure): the outer box is written walled (kind 3) and
   the nine-by-nine inside reset to plain, so the wall that remains is
   the one-square ring between them; carved squares (kind 8) are left
   alone by both passes. On the first dungeon level only, an entrance
   (place_door, the placer at 1511:000D) lands in the middle
   of a side wall - column plus five when entrance_side is nought, minus
   five otherwise. */
int wall_enclosure(int center_row, int center_column, int entrance_side)
{
    register int row;
    register int column;

    for (row = center_row - 5; row <= center_row + 5; ++row) {
        for (column = center_column - 5;
             column <= center_column + 5; ++column) {
            if (position_in_bounds(row, column) &&
                shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_WALL)
                set_square_kind(row, column, 3, 0);
        }
    }
    for (row = center_row - 4; row <= center_row + 4; ++row) {
        for (column = center_column - 4;
             column <= center_column + 4; ++column) {
            if (position_in_bounds(row, column) &&
                shared_game_state.grid[row][column].terrain !=
                    QMAJIK_TERRAIN_WALL)
                reset_square(row, column, 0);
        }
    }
    if (shared_game_state.dungeon_level == 1) {
        if (entrance_side == 0)
            place_door(center_row, center_column + 5,
                                shared_game_state.dungeon_level);
        else
            place_door(center_row, center_column - 5,
                                shared_game_state.dungeon_level);
    }
    return 0;
}
/* ===== End inlined source: maparea.c ===== */
#undef shared_map_state
#undef map_row
#undef map_cell
#undef shared_map_state_record

#define shared_map_state_record population_shared_map_state_record
#define map_cell population_map_cell
#define map_row population_map_row
/* ===== Begin inlined source: poprec.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Floor-scatter record chains laid on open squares, recovered from MAJIK.EXE. */


/* Scatter three-record chains over twenty-five open-floor squares (the
   mapall TU's scatter_random_object_groups; run for the rare
   floor-scatter maps only). Each chain - built by make_record
   with (kind, strength, magnitude, tag, handler) - is a map-field
   record (tag QMAJIK_TAG_MAP_FIELD, map-field handler, magnitude d10), a
   position record
   whose magnitude packs the square as (row << 8) | column, and a
   field-upkeep record with the recovered upkeep magnitude and tag; the
   first two get their low flag bit set as they attach. Past dungeon
   level twenty, half the squares also get a chained cell entity. */
int populate_random_linked_records()
{
    qmajik_pool_record far *primary_record;
    qmajik_pool_record far *position_record;
    qmajik_pool_record far *guard_record;
    int index;
    register int row;
    register int column;

    for (index = 0; index < 25; ++index) {
        do {
            row = random_below(98) + 1;
            column = random_below(48) + 1;
        } while (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED);

        primary_record = make_record(QMAJIK_EFFECT_MAP_FIELD, 0, random_below(10),
                                        QMAJIK_TAG_MAP_FIELD,
                                        QMAJIK_HANDLER_MAP_FIELD);
        primary_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        position_record = make_record(QMAJIK_EFFECT_FIELD_POSITION, 0,
                                         (row << QMAJIK_FIELD_POSITION_ROW_SHIFT) |
                                             column, 0, 0);
        insert_node_after(primary_record, position_record);
        position_record->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        guard_record = make_record(
            QMAJIK_EFFECT_FIELD_UPKEEP, 0, QMAJIK_FIELD_UPKEEP_MAGNITUDE,
            QMAJIK_TAG_FIELD_UPKEEP, 0);
        insert_node_after(position_record, guard_record);
        add_node_chain_to_cell(row, column, primary_record);

        if (shared_game_state.dungeon_level > 20 && random_below(20) < 10)
            create_chained_cell_entity(row, column);
    }
    return 0;
}
/* ===== End inlined source: poprec.c ===== */
#undef shared_map_state
#undef map_row
#undef map_cell
#undef shared_map_state_record

/* ===== Begin inlined source: tenitems.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Manufacture a fixed batch of items and scatter them on the map. */

#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Make ten class-9, kind-7 things at the dungeon level - the maker's
   variant and both choices left to it (-1) - and set each down on the
   map; row and column nought let the placement search roam. */
int place_ten_generated_items(void)
{
    int index;
    void far *object;

    for (index = 0; index < QMAJIK_SCATTERED_ITEM_COUNT; ++index) {
        object = manufacture_item(QMAJIK_SCATTERED_ITEM_CLASS,
                                  QMAJIK_SCATTERED_ITEM_KIND,
                                  QMAJIK_RANDOM_CHOICE,
                                  current_level,
                                  QMAJIK_RANDOM_CHOICE,
                                  QMAJIK_RANDOM_CHOICE);
        if (object != 0)
            place_on_map(0, 0, object);
    }
    return 0;
}
/* ===== End inlined source: tenitems.c ===== */
#define trap_position_is_valid position_in_bounds
/* ===== Begin inlined source: trapgen.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Room darkening pass (sinks light records with depth) recovered from MAJIK.EXE. */

/* Partial view of the game-state block at DGROUP 0x40570 (see
   recomp/NAMING.md): only the grid pointer and the dungeon level are
   read here. */

/* Contextual name for the canonical room-light effect. */
typedef qmajik_effect_record room_light_record;

/* shared_game_state / trap_record_groups are historical names, frozen with the
   fragment's manifest: this pass darkens rooms. trap_record_groups is
   the record list table at 0x40AD2, reached through the list-table
   anchor floor_list_table (0x40ACA). */
extern unsigned char floor_list_table;
#define trap_record_groups \
    (*(room_light_record far * far * far *)(&floor_list_table + 8U))

/* Darken the dungeon's rooms (MAJIK+0x09C9F; the shims' darken_rooms;
   its one caller only enters past dungeon level twenty). One region per
   twenty levels plus one: each region rolls the whole map for a plain
   (kind 6) base square, then lands regions-times-three marks on plain,
   in-bounds squares within the region's band of the base. A mark finds
   the square's cell-light record on the room-slot chain
   (find_record_by_kind walks the kind word) - making and attaching an
   empty one when there is none, and sinks its magnitude by 120 per ten
   levels of depth. Both search loops look at square (0,0) before their
   first roll, exactly as the original jumps straight to its tests. */
int darken_rooms(void)
{
    int base_row;
    int base_column;
    int region;
    int mark;
    room_light_record far *light;
    register int row;
    register int column;

    for (region = 0;
         region < shared_game_state.dungeon_level / 20 + 1;
         region++) {
        base_row = 0;
        base_column = 0;
        while (shared_game_state.grid[base_row][base_column].terrain != QMAJIK_TERRAIN_PLAIN) {
            base_row = random_below(96) + 2;
            base_column = random_below(46) + 2;
        }
        for (mark = 0;
             mark < (shared_game_state.dungeon_level / 20 + 1) * 3;
             mark++) {
            row = 0;
            column = row;
            while (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_PLAIN ||
                   trap_position_is_valid(row, column) == 0) {
                row = shared_game_state.dungeon_level / 20 + base_row + 1 -
                      random_below((shared_game_state.dungeon_level / 20 + 1) * 2);
                column = shared_game_state.dungeon_level / 20 + base_column + 1 -
                         random_below((shared_game_state.dungeon_level / 20 + 1) * 2);
            }
            if ((light = (room_light_record far *)find_record_by_kind(
                     trap_record_groups[
                         shared_game_state.grid[row][column].record_list],
                     QMAJIK_EFFECT_CELL_LIGHT)) == 0) {
                light = make_record(QMAJIK_EFFECT_CELL_LIGHT, 0, 0, 0, 0);
                add_node_chain_to_cell(row, column, light);
            }
            light->magnitude -= (shared_game_state.dungeon_level / 10) * 120;
        }
    }
    return 0;
}
/* ===== End inlined source: trapgen.c ===== */
#undef trap_position_is_valid

/*
 * mapgen.c's room-shape and pass names, bound to the fragments above.
 * The lockstep shims verified several under their own names: the
 * "circular room" shapes are the blast family (blast_wide_circle,
 * blast_circle, blast_close_circle, blast_around at 0x8063/0x83A2/
 * 0x87E9/0x8DE5), carve_rect_room_with_block is carve_room (0x869B),
 * carve_directional_wedge is dig_corridor (0x8BCA), and
 * scatter_random_kind25_deductions is the room darkener (0x9C9F).
 */
#define random_one_to random_below
#define set_map_border_walls wall_the_border
#define carve_random_walk_corridors generate_expanding_map_paths
#define walk_scatter_features trace_veins
#define carve_random_room carve_random_map_rectangle
#define carve_circular_room blast_wide_circle
#define carve_disk_with_pillars blast_circle
#define carve_directional_wedge dig_corridor
#define carve_rect_room_with_block carve_room
#define carve_spoke_room blast_around
#define carve_radial_wedges_and_scatter place_surrounding_map_features
#define carve_small_circular_room blast_close_circle
#define carve_room_and_populate stock_enclosure_room
#define carve_bresenham_corridor generate_terrain_path
#define scatter_random_kind25_deductions darken_rooms
#define replace_cell_state_6_with_2 normalize_map_state_six
#define set_inner_cells_state_8_to_3 normalize_inner_map_state_eight
#define scatter_random_object_groups populate_random_linked_records
/* ===== Begin inlined source: mapgen.c ===== */
#include "qapi.h"
#include "maprdata.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x09E77 (174E:2997).
 *
 * Builds the varied dungeon layout: a corridor pass, a five-by-eight
 * lattice of rolled room shapes, corridors joining what did not land on
 * anything, and the closing terrain passes.
 *
 * This function is laid out in screen terms: its lattice rows span the
 * grid's 50-wide axis and its lattice columns the 100-long axis, while
 * the grid helpers call the 100-long axis "row" - so row_positions feed
 * the callees' column arguments and column_positions their row
 * arguments at every call.
 */

#include <stdlib.h>

enum mapgen_layout {
    MAPGEN_FLOOR_SCATTER_FLAG_OFFSET = 70,
    MAPGEN_LATTICE_ROWS = 5,
    MAPGEN_LATTICE_COLUMNS = 8,
    MAPGEN_ROW_SPACING = 9,
    MAPGEN_COLUMN_SPACING = 13,
    MAPGEN_MINIMUM_ROOM_CENTER = 6,
    MAPGEN_MAXIMUM_ROW_CENTER = 44,
    MAPGEN_MAXIMUM_COLUMN_CENTER = 94,
    MAPGEN_RANDOM_ROW_RANGE = 96,
    MAPGEN_RANDOM_COLUMN_RANGE = 46,
    MAPGEN_RANDOM_POSITION_BASE = 2
};

enum mapgen_corridor_style {
    MAPGEN_CORRIDOR_STYLE_ROLL = 4,
    MAPGEN_BOUNCING_CORRIDORS = 1,
    MAPGEN_ROOK_VEINS = 2,
    MAPGEN_BISHOP_VEINS = 3,
    MAPGEN_ALL_DIRECTION_VEINS = 4,
    MAPGEN_VEIN_WALK_DEFAULT_MODE = 0,
    MAPGEN_ROOK_WALK_DIRECTIONS = 1,
    MAPGEN_BISHOP_WALK_DIRECTIONS = 2,
    MAPGEN_ALL_WALK_DIRECTIONS = 3
};

enum mapgen_room_shape {
    MAPGEN_ROOM_SHAPE_ROLL = 9,
    MAPGEN_RECTANGULAR_ROOM = 1,
    MAPGEN_CIRCULAR_ROOM = 2,
    MAPGEN_PILLARED_DISK_ROOM = 3,
    MAPGEN_DIRECTIONAL_WEDGE_ROOM = 4,
    MAPGEN_BLOCKED_RECTANGULAR_ROOM = 5,
    MAPGEN_SPOKE_ROOM = 6,
    MAPGEN_RADIAL_WEDGE_ROOM = 7,
    MAPGEN_SMALL_CIRCULAR_ROOM = 8,
    MAPGEN_POPULATED_ROOM = 9,
    MAPGEN_POPULATED_ROOM_MINIMUM_LEVEL = 7
};

enum mapgen_rule {
    MAPGEN_ROOM_PLAN_CENTER = 20,
    MAPGEN_ROOM_PLAN_WIDTH = 20,
    MAPGEN_DARK_ROOM_MINIMUM_LEVEL = 20,
    MAPGEN_FLOOR_SCATTER_MINIMUM_LEVEL = 10,
    MAPGEN_FLOOR_SCATTER_ROLL = 40,
    MAPGEN_FLOOR_SCATTER_LIMIT = 4
};

/* One 8-byte grid square (see recomp/NAMING.md); only the terrain word
   is read here. */
#define world_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))


/* Cleared for every map and set only when the object groups are
   scattered over the floor. */
#define floor_scatter_enabled \
    (*(int near *)((unsigned char near *)&map_runtime_data + \
                   MAPGEN_FLOOR_SCATTER_FLAG_OFFSET))

/* Build the varied dungeon (the mapall TU's build_varied_map). After
   the border, a d4 picks the corridor pass: the bouncing maze, or a
   vein walk in one of its three styles (rook-wise, bishop-wise, any of
   nine). A centred roll of twenty around twenty plans that many rooms
   on the five-by-eight lattice (duplicates collapse); each planned room
   clamps its position into the map and rolls a d9 shape - rectangle,
   wide circle blast, two-pass circle, bent corridor, carve-and-shrink
   room, star blast, four corridor arms with a hoard, close circle
   blast, or (past level seven) the stocked enclosure. Every shape
   answers whether it touched something already dug; if none did, the
   first planned room is tied by corridor to a random marked square,
   and every untouched room is then tied to its nearest connected
   neighbour. The closing passes darken rooms past level twenty
   (scatter_random_kind25_deductions binds to the darkening pass), fold
   plain squares to open floor, open the inner carved walls, and - past
   level ten, three times in forty - scatter the floor object groups. */
int generate_large_map(void)
{
    int room_planned[QMAJIK_ROOM_PLAN_DIMENSION][QMAJIK_ROOM_PLAN_DIMENSION];
    int room_connected[QMAJIK_ROOM_PLAN_DIMENSION][QMAJIK_ROOM_PLAN_DIMENSION];
    int room_index;
    int room_shape;
    int column_position;
    int row_position;
    int candidate_row;
    int candidate_column;
    int candidate_index;
    int nearest_index;
    int any_connected;
    int lattice_rows;
    int lattice_columns;
    int row_positions[QMAJIK_ROOM_PLAN_CAPACITY];
    int column_positions[QMAJIK_ROOM_PLAN_CAPACITY];
    register int row;
    register int column;

    set_map_border_walls();
    floor_scatter_enabled = 0;
    /* The style roll lands in the row register, as the original has it. */
    row = random_one_to(MAPGEN_CORRIDOR_STYLE_ROLL);
    switch (row) {
    case MAPGEN_BOUNCING_CORRIDORS:
        carve_random_walk_corridors();
        break;
    case MAPGEN_ROOK_VEINS:
        walk_scatter_features(MAPGEN_ROOK_WALK_DIRECTIONS,
                              MAPGEN_VEIN_WALK_DEFAULT_MODE);
        break;
    case MAPGEN_BISHOP_VEINS:
        walk_scatter_features(MAPGEN_BISHOP_WALK_DIRECTIONS,
                              MAPGEN_VEIN_WALK_DEFAULT_MODE);
        break;
    case MAPGEN_ALL_DIRECTION_VEINS:
        walk_scatter_features(MAPGEN_ALL_WALK_DIRECTIONS,
                              MAPGEN_VEIN_WALK_DEFAULT_MODE);
        break;
    }

    lattice_rows = MAPGEN_LATTICE_ROWS;
    lattice_columns = MAPGEN_LATTICE_COLUMNS;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            room_connected[row][column] = 0;
            room_planned[row][column] = 0;
        }
    }

    room_index = centred_roll(MAPGEN_ROOM_PLAN_CENTER,
                              MAPGEN_ROOM_PLAN_WIDTH);
    for (row = 0; row < room_index; ++row)
        room_planned[rand() % lattice_rows][rand() % lattice_columns] = 1;

    room_index = 0;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            if (room_planned[row][column] == 1) {
                row_positions[room_index] = row * MAPGEN_ROW_SPACING;
                row_positions[room_index] =
                    row_positions[room_index] > MAPGEN_MAXIMUM_ROW_CENTER ?
                        MAPGEN_MAXIMUM_ROW_CENTER : row_positions[room_index];
                row_position = row_positions[room_index] =
                    row_positions[room_index] <= MAPGEN_MINIMUM_ROOM_CENTER ?
                        MAPGEN_MINIMUM_ROOM_CENTER : row_positions[room_index];

                column_positions[room_index] =
                    column * MAPGEN_COLUMN_SPACING;
                column_positions[room_index] =
                    column_positions[room_index] >
                            MAPGEN_MAXIMUM_COLUMN_CENTER ?
                        MAPGEN_MAXIMUM_COLUMN_CENTER :
                        column_positions[room_index];
                column_position = column_positions[room_index] =
                    column_positions[room_index] <=
                            MAPGEN_MINIMUM_ROOM_CENTER ?
                        MAPGEN_MINIMUM_ROOM_CENTER :
                        column_positions[room_index];

                room_shape = random_one_to(MAPGEN_ROOM_SHAPE_ROLL);
                switch (room_shape) {
                case MAPGEN_RECTANGULAR_ROOM:
                    room_connected[row][column] =
                        carve_random_room(column_position, row_position);
                    break;
                case MAPGEN_CIRCULAR_ROOM:
circular_room:
                    room_connected[row][column] =
                        carve_circular_room(column_position, row_position);
                    break;
                case MAPGEN_PILLARED_DISK_ROOM:
                    room_connected[row][column] =
                        carve_disk_with_pillars(column_position, row_position);
                    break;
                case MAPGEN_DIRECTIONAL_WEDGE_ROOM:
                    room_connected[row][column] = carve_directional_wedge(
                        column_position, row_position, 0, 0);
                    break;
                case MAPGEN_BLOCKED_RECTANGULAR_ROOM:
                    room_connected[row][column] = carve_rect_room_with_block(
                        column_position, row_position);
                    break;
                case MAPGEN_SPOKE_ROOM:
                    room_connected[row][column] =
                        carve_spoke_room(column_position, row_position);
                    break;
                case MAPGEN_RADIAL_WEDGE_ROOM:
                    room_connected[row][column] =
                        carve_radial_wedges_and_scatter(column_position,
                                                        row_position);
                    break;
                case MAPGEN_SMALL_CIRCULAR_ROOM:
                    room_connected[row][column] =
                        carve_small_circular_room(column_position,
                                                  row_position);
                    break;
                case MAPGEN_POPULATED_ROOM:
                    if (current_level <= MAPGEN_POPULATED_ROOM_MINIMUM_LEVEL)
                        goto circular_room;
                    room_connected[row][column] =
                        carve_room_and_populate(column_position, row_position);
                    break;
                }
            }
            ++room_index;
        }
    }

    any_connected = 0;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            if (room_planned[row][column] == 1 &&
                room_connected[row][column] == 1)
                any_connected = 1;
        }
    }

    if (any_connected == 0) {
        room_index = 0;
        for (row = 0; row < lattice_rows; ++row) {
            for (column = 0; column < lattice_columns; ++column) {
                if (room_planned[row][column] == 1) {
                    do {
                        candidate_row = rand() % MAPGEN_RANDOM_ROW_RANGE +
                                        MAPGEN_RANDOM_POSITION_BASE;
                        candidate_column =
                            rand() % MAPGEN_RANDOM_COLUMN_RANGE +
                            MAPGEN_RANDOM_POSITION_BASE;
                    } while (world_grid[candidate_row]
                                 .cells[candidate_column].terrain != QMAJIK_TERRAIN_OCCUPIED);
                    carve_bresenham_corridor(
                        column_positions[room_index],
                        row_positions[room_index], candidate_row,
                        candidate_column, QMAJIK_TERRAIN_OCCUPIED);
                    room_connected[row][column] = 1;
                    goto connect_isolated;
                }
                ++room_index;
            }
        }
    }

connect_isolated:
    room_index = 0;
    for (row = 0; row < lattice_rows; ++row) {
        for (column = 0; column < lattice_columns; ++column) {
            if (room_planned[row][column] == 1 &&
                room_connected[row][column] == 0) {
                nearest_index = -1;
                candidate_index = 0;
                for (candidate_row = 0; candidate_row < lattice_rows;
                     ++candidate_row) {
                    for (candidate_column = 0;
                         candidate_column < lattice_columns;
                         ++candidate_column) {
                        if (room_planned[candidate_row][candidate_column] == 1 &&
                            room_connected[candidate_row][candidate_column] == 1 &&
                            (nearest_index == -1 ||
                             abs(column_positions[candidate_index] -
                                 column_positions[room_index]) +
                                     abs(row_positions[candidate_index] -
                                         row_positions[room_index]) <
                                 abs(column_positions[nearest_index] -
                                     column_positions[room_index]) +
                                     abs(row_positions[nearest_index] -
                                         row_positions[room_index])))
                            nearest_index = candidate_index;
                        ++candidate_index;
                    }
                }
                carve_bresenham_corridor(
                    column_positions[room_index], row_positions[room_index],
                    column_positions[nearest_index],
                    row_positions[nearest_index],
                    QMAJIK_TERRAIN_OCCUPIED);
            }
            ++room_index;
        }
    }

    if (current_level > MAPGEN_DARK_ROOM_MINIMUM_LEVEL)
        scatter_random_kind25_deductions();
    replace_cell_state_6_with_2();
    set_inner_cells_state_8_to_3();
    if (current_level > MAPGEN_FLOOR_SCATTER_MINIMUM_LEVEL &&
        random_one_to(MAPGEN_FLOOR_SCATTER_ROLL) <
            MAPGEN_FLOOR_SCATTER_LIMIT) {
        floor_scatter_enabled = 1;
        scatter_random_object_groups();
    }
    return 0;
}
/* ===== End inlined source: mapgen.c ===== */
#undef scatter_random_object_groups
#undef set_inner_cells_state_8_to_3
#undef replace_cell_state_6_with_2
#undef scatter_random_kind25_deductions
#undef carve_bresenham_corridor
#undef carve_room_and_populate
#undef carve_small_circular_room
#undef carve_radial_wedges_and_scatter
#undef carve_spoke_room
#undef carve_rect_room_with_block
#undef carve_directional_wedge
#undef carve_disk_with_pillars
#undef carve_circular_room
#undef carve_random_room
#undef walk_scatter_features
#undef carve_random_walk_corridors
#undef set_map_border_walls
#undef random_one_to

/* ===== Begin inlined source: wallrect.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Write the fixed walled rectangle used by map generation. */


/* Write the walled kind (3) over the fixed sixteen-by-fifteen block at
   rows 46..61, columns 6..20. No caller survives in the recovered
   source; the pass is kept because the original binary carries it. */
int wall_fixed_map_rectangle(void)
{
    int row;
    int column;

    for (row = QMAJIK_FIXED_WALL_TOP_ROW;
         row < QMAJIK_FIXED_WALL_BOTTOM_ROW_EXCLUSIVE;
         ++row)
        for (column = QMAJIK_FIXED_WALL_LEFT_COLUMN;
             column < QMAJIK_FIXED_WALL_RIGHT_COLUMN_EXCLUSIVE;
             ++column)
            set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
    return 0;
}
/* ===== End inlined source: wallrect.c ===== */
/* ===== Begin inlined source: levelsup.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Fixed supplies placed after every map, recovered from MAJIK.EXE. */


/* Make four class-9 things at the given level - two of kind 6 and two
   of kind 5, the maker's variant and both choices left to it (-1) - and
   set each down on the map; row and column nought let the placement
   search roam. Runs once per generated level, after the actors. */
int spawn_level_supplies(int dungeon_level)
{
    void far *supply_item;
    register int supply_level;

    supply_level = dungeon_level;
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_FIRST_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_FIRST_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_SECOND_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_SECOND_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    return 0;
}
/* ===== End inlined source: levelsup.c ===== */

#define shared_map_state_record shape_shared_map_state_record
/* ===== Begin inlined source: mapshape.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Walled-building outlines with rolled doors, recovered from MAJIK.EXE. */


/* The door placer (place_door, 1511:000D) is depth-gated at
   level 40: the builders pass 39 where a door must always land and 41
   where the placer's past-forty roll may skip it. */

/* Outline a ten-by-ten building: its walls are written walled (kind 3)
   and each wall square rolls a d20 under 2 for a forced-depth door.
   A doorless building gets one forced into the middle of each wall. */
int build_square_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + QMAJIK_BUILDING_EDGE_INSET;
         row < base_row + QMAJIK_SQUARE_BUILDING_SPAN; row++) {
        for (column = base_column + QMAJIK_BUILDING_EDGE_INSET;
             column < base_column + QMAJIK_SQUARE_BUILDING_SPAN;
             column++) {
            if (base_row + QMAJIK_BUILDING_EDGE_INSET == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_BUILDING_EDGE_INSET == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_row + QMAJIK_SQUARE_BUILDING_LAST == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_SQUARE_BUILDING_LAST == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_FORCED_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0) {
        place_door(base_row + QMAJIK_BUILDING_EDGE_INSET,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_SQUARE_BUILDING_LAST,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   base_column + QMAJIK_BUILDING_EDGE_INSET,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   base_column + QMAJIK_SQUARE_BUILDING_LAST,
                   QMAJIK_FORCED_DOOR_DEPTH);
    }
    return 0;
}

/* Outline a twenty-by-ten building the same way, but its wall doors are
   rolled at depth 41 - past the placer's deep threshold, so some are
   skipped - while the four fallback doors use the forced depth. */
int build_large_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + QMAJIK_BUILDING_EDGE_INSET;
         row < base_row + QMAJIK_LARGE_BUILDING_SPAN; row++) {
        for (column = base_column + QMAJIK_BUILDING_EDGE_INSET;
             column < base_column + QMAJIK_SQUARE_BUILDING_SPAN;
             column++) {
            if (base_row + QMAJIK_BUILDING_EDGE_INSET == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_BUILDING_EDGE_INSET == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_SQUARE_BUILDING_LAST == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_row + QMAJIK_LARGE_BUILDING_LAST == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0) {
        place_door(base_row + QMAJIK_BUILDING_EDGE_INSET,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_LARGE_BUILDING_LAST,
                   base_column + QMAJIK_SQUARE_BUILDING_MIDDLE,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_LARGE_BUILDING_MIDDLE,
                   base_column + QMAJIK_BUILDING_EDGE_INSET,
                   QMAJIK_FORCED_DOOR_DEPTH);
        place_door(base_row + QMAJIK_LARGE_BUILDING_MIDDLE,
                   base_column + QMAJIK_SQUARE_BUILDING_LAST,
                   QMAJIK_FORCED_DOOR_DEPTH);
    }
    return 0;
}

/* Outline a six-by-six building with optional wall doors and one forced
   fallback door, then drop a hoard (drop_hoard, the
   dropper at 1511:172C) of level/5+1 pieces made at the dungeon level
   in its middle. */
int build_small_map_feature(int base_row, int base_column)
{
    int placed_a_door;
    register int row;
    register int column;

    placed_a_door = 0;
    for (row = base_row + QMAJIK_BUILDING_EDGE_INSET;
         row < base_row + QMAJIK_SMALL_BUILDING_SPAN; row++) {
        for (column = base_column + QMAJIK_BUILDING_EDGE_INSET;
             column < base_column + QMAJIK_SMALL_BUILDING_SPAN;
             column++) {
            if (base_row + QMAJIK_BUILDING_EDGE_INSET == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_BUILDING_EDGE_INSET == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_row + QMAJIK_SMALL_BUILDING_LAST == row) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
            if (base_column + QMAJIK_SMALL_BUILDING_LAST == column) {
                set_square_kind(row, column, QMAJIK_TERRAIN_WALLED, 0);
                if (random_below(QMAJIK_BUILDING_DOOR_ROLL) <
                    QMAJIK_BUILDING_DOOR_UNDER) {
                    place_door(row, column, QMAJIK_OPTIONAL_DOOR_DEPTH);
                    placed_a_door = 1;
                }
            }
        }
    }

    if (placed_a_door == 0)
        place_door(base_row + QMAJIK_SMALL_BUILDING_MIDDLE,
                   base_column + QMAJIK_SMALL_BUILDING_LAST,
                   QMAJIK_FORCED_DOOR_DEPTH);

    drop_hoard(shared_game_state.dungeon_level,
                  shared_game_state.dungeon_level /
                      QMAJIK_SMALL_HOARD_DIVISOR +
                      QMAJIK_SMALL_HOARD_BASE,
                  base_row + QMAJIK_SMALL_BUILDING_MIDDLE,
                  base_column + QMAJIK_SMALL_BUILDING_MIDDLE);
    return 0;
}
/* ===== End inlined source: mapshape.c ===== */
#undef shared_map_state
#undef shared_map_state_record

/* ===== Begin inlined source: mapscat.c ===== */
#include "qapi.h"
/* Structured layout: a lattice of walled buildings, recovered from MAJIK.EXE. */

enum structured_map_rule {
    STRUCTURED_MAP_LATTICE_ROWS = 4,
    STRUCTURED_MAP_LATTICE_COLUMNS = 9,
    STRUCTURED_MAP_BLOCK_SPACING = 10,
    STRUCTURED_MAP_BUILDING_CENTER_OFFSET = 5,
    STRUCTURED_MAP_SMALL_FEATURE_OFFSET = 7,
    STRUCTURED_MAP_LAST_DOUBLE_WIDTH_COLUMN = 7,
    STRUCTURED_MAP_LARGE_ROLL = 10,
    STRUCTURED_MAP_LARGE_ROLL_LIMIT = 6,
    STRUCTURED_MAP_SMALL_ROLL = 20,
    STRUCTURED_MAP_SMALL_ROLL_LIMIT = 8,
    STRUCTURED_MAP_ADJACENT_SMALL_LIMIT = 13,
    STRUCTURED_MAP_SQUARE_ROLL = 20,
    STRUCTURED_MAP_SQUARE_ROLL_LIMIT = 16
};


/* Build the structured map (the mapall TU's build_structured_map): wall
   the border, then walk a four-by-nine lattice of ten-square blocks.
   Six in ten blocks (while the column allows the double width) take a
   large twenty-by-ten building - sometimes with a small one inside and
   another in the next block, which is skipped. The rest roll for a
   square building (sixteen in twenty) and a small one (eight in
   twenty). Plain squares (kind 6) are folded back to open floor at the
   end. */
int scatter_small_map_features(void)
{
    register int row;
    register int column;

    wall_the_border();
    for (row = 0; row < STRUCTURED_MAP_LATTICE_ROWS; ++row) {
        for (column = 0; column < STRUCTURED_MAP_LATTICE_COLUMNS;
             ++column) {
            if (random_below(STRUCTURED_MAP_LARGE_ROLL) <
                    STRUCTURED_MAP_LARGE_ROLL_LIMIT &&
                column <= STRUCTURED_MAP_LAST_DOUBLE_WIDTH_COLUMN) {
                build_large_map_feature(
                    column * STRUCTURED_MAP_BLOCK_SPACING +
                        STRUCTURED_MAP_BUILDING_CENTER_OFFSET,
                    row * STRUCTURED_MAP_BLOCK_SPACING +
                        STRUCTURED_MAP_BUILDING_CENTER_OFFSET);
                if (random_below(STRUCTURED_MAP_SMALL_ROLL) <
                    STRUCTURED_MAP_SMALL_ROLL_LIMIT) {
                    build_small_map_feature(
                        column * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET,
                        row * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET);
                    if (random_below(STRUCTURED_MAP_SMALL_ROLL) <
                        STRUCTURED_MAP_ADJACENT_SMALL_LIMIT)
                        build_small_map_feature(
                            (column + 1) * STRUCTURED_MAP_BLOCK_SPACING +
                                STRUCTURED_MAP_SMALL_FEATURE_OFFSET,
                            row * STRUCTURED_MAP_BLOCK_SPACING +
                                STRUCTURED_MAP_SMALL_FEATURE_OFFSET);
                }
                ++column;
            } else {
                if (random_below(STRUCTURED_MAP_SQUARE_ROLL) <
                    STRUCTURED_MAP_SQUARE_ROLL_LIMIT)
                    build_square_map_feature(
                        column * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_BUILDING_CENTER_OFFSET,
                        row * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_BUILDING_CENTER_OFFSET);
                if (random_below(STRUCTURED_MAP_SMALL_ROLL) <
                    STRUCTURED_MAP_SMALL_ROLL_LIMIT)
                    build_small_map_feature(
                        column * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET,
                        row * STRUCTURED_MAP_BLOCK_SPACING +
                            STRUCTURED_MAP_SMALL_FEATURE_OFFSET);
            }
        }
    }
    normalize_map_state_six();
    return 0;
}
/* ===== End inlined source: mapscat.c ===== */
#define carve_map_line generate_terrain_path
/* ===== Begin inlined source: maprect.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Random corridor web for the corridor-only layout, recovered from MAJIK.EXE. */

/* carve_map_line is the Bresenham corridor digger (the mapall TU binds
   it to generate_terrain_path); the x names follow the grid's long
   axis, its row index. */
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Dig level+10 corridors between random in-bounds points (no stop
   kind), then fold the plain squares (kind 6) back to open floor. The
   corridor-only layout is built from this alone. */
int create_random_map_paths(void)
{
    register int path;
    register int first_x;
    int first_y;
    int second_x;
    int second_y;

    for (path = 0; path < current_level + 10; ++path) {
        first_x = random_below(96) + 1;
        first_y = random_below(46) + 1;
        second_x = random_below(96) + 1;
        second_y = random_below(46) + 1;
        carve_map_line(first_x, first_y, second_x, second_y, 0);
    }
    normalize_map_state_six();
    return 0;
}
/* ===== End inlined source: maprect.c ===== */
#undef carve_map_line
#define initialize_map_grid raze_the_map
#define build_structured_map scatter_small_map_features
#define build_varied_map generate_large_map
/* ===== Begin inlined source: mapsetup.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Top-level map-generation selector recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
/* The two homes of the level's rubble glyph (see mapcode.c). */
#define map_code_byte (*(unsigned char far *)(&item_definition_data + 16600U))
#define chosen_rubble_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Roll which of the three layouts this level gets, and build it. Two in
   twenty: the structured town - rubble forced to the primary rubble glyph,
   (initialize_map_grid binds to the razing pass), every square flooded
   open, and the walled buildings laid out. Otherwise two in twenty of
   the rest: the corridor web over a razed map. Everything else: the
   varied dungeon (build_varied_map binds to generate_large_map). Each
   path stocks the level's items - the structured town skips
   populate_generated_items and passes mode 1 to the stocker - and
   every path ends by placing the four origin things. */
int generate_level_map(void)
{
    if (random_below(20) < 3) {
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH;
        initialize_map_grid();
        clear_all_cells();
        build_structured_map();
        goto finish_mode_one;
    }

    if (random_below(20) >= 3)
        goto finish_mode_zero;

    choose_rubble_glyph();
    initialize_map_grid();
    create_random_map_paths();
    populate_generated_items(current_level);

finish_mode_one:
    populate_level_actors(current_level, 1);
    goto map_ready;

finish_mode_zero:
    choose_rubble_glyph();
    initialize_map_grid();
    build_varied_map();
    populate_generated_items(current_level);
    populate_level_actors(current_level, 0);

map_ready:
    spawn_level_supplies(current_level);
    return 0;
}
/* ===== End inlined source: mapsetup.c ===== */
#undef build_varied_map
#undef build_structured_map
#undef initialize_map_grid
/* ===== Begin inlined source: mapcode.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Rubble-glyph choice for the level, recovered from MAJIK.EXE. */

extern unsigned char item_definition_data;
/* The chosen glyph lands twice: as a byte inside the ground-glyph table
   region (0x44BB8, item_definition_data + 16600) and as the word at 0x4057A the
   drawing code reads. */
#define map_code_byte (*(unsigned char far *)(&item_definition_data + 16600U))
#define chosen_rubble_word (*(int far *)(QMAJIK_GAME_DATA_BASE + 10U))

/* Choose the level's rubble glyph (MAJIK+0x0AEA5; the shims'
   choose_rubble_glyph): a d5 picks one of the five recovered rubble glyphs
   and writes it to both homes. */
int choose_rubble_glyph(void)
{
    register int choice;

    choice = random_below(5);
    switch (choice) {
    case 1:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH;
        break;
    case 2:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_ONE;
        break;
    case 3:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_TWO;
        break;
    case 4:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_THREE;
        break;
    case 5:
        chosen_rubble_word = map_code_byte = QMAJIK_RUBBLE_GLYPH_FOUR;
        break;
    }
    return 0;
}
/* ===== End inlined source: mapcode.c ===== */
