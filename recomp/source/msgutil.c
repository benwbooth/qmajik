#include "gstate.h"
/* Message-area helpers, dice, and record preparation recovered from MAJIK.EXE. */

/*
 * Partial view of the display blocks anchored on the public video_class
 * (the video-class word at 0x522B1): the setup block at 0x51940 runs into
 * the presentation context at 0x522Bx (see recomp/NAMING-catalog.md s.12).
 * Only the fields this file reads are load-bearing; the rest is split out
 * by the verified layout so no offset moves.
 */
struct display_constants_record {
    char spare_setup[0x0c];        /* undetermined head of the setup block (0x51940) */
    int line_limit;                /* +0x0c: characters per text line (0x5194C) */
    int panel_gap;                 /* +0x0e: CGA panel gap (0x5194E) */
    char spare_sizing[6];          /* +0x10: undetermined */
    int scroll_early;              /* +0x16: non-zero scrolls the message area a line early (0x51956) */
    char spare_pace[4];            /* +0x18: undetermined */
    int machine_pace;              /* +0x1c: machine-speed class from timer calibration (0x5195C) */
    int layer_colours[3];          /* +0x1e: CGA layer colour words (0x5195E) */
    unsigned char kind_remap[256]; /* +0x24: the glyph table's per-kind remap (0x51964) */
    char spare_view[4];            /* +0x124: undetermined */
    int view_frame[4];             /* +0x128: map-view box left/top/right/bottom (0x51A68) */
    void far *loaded_picture;      /* +0x130: (0x51A70) */
    char tile_name_prefix[5];      /* +0x134: tile-set name buffer (0x51A74) */
    char layer_table[0x834];       /* +0x139: three ten-byte layers per glyph kind (0x51A79) */
    char spare_layers[4];          /* +0x96d: undetermined */
    int video_style;               /* +0x971: video class (0x522B1): 0 CGA mono, 1 EGA/VGA,
                                      2 CGA colour; style 2 doubles text width */
    void far *tile_images[6];      /* +0x973: tile images from the tile file (0x522B3) */
    int step_across;               /* +0x98b: a square's pixel step across (0x522CB) */
    int region_squares;            /* +0x98d: squares per saved region (0x522CD) */
    char spare_region[4];          /* +0x98f: undetermined */
    int message_x;                 /* +0x993: message-cell pixel step and left inset (0x522D3) */
    int char_width;                /* +0x995: width measured from "A", widened by one (0x522D5) */
    char spare_metric[2];          /* +0x997: undetermined */
    int ring_colour;               /* +0x999: (0x522D9) */
    int inner_colour;              /* +0x99b: (0x522DB) */
    int text_color;                /* +0x99d: message text colour (0x522DD) */
    char spare_colour[2];          /* +0x99f: undetermined */
    int second_colour;             /* +0x9a1: (0x522E1) */
    int step_down;                 /* +0x9a3: a square's pixel step down (0x522E3) */
    char spare_step[4];            /* +0x9a5: undetermined */
    int char_height;               /* +0x9a9: measured character height (0x522E9) */
    int run_limit;                 /* +0x9ab: cells per wipe run (0x522EB) */
};

/*
 * Partial view of the game-state block at DGROUP 0x40570 (see
 * recomp/NAMING.md): this file reads the view extents, the wipe tile and
 * region buffer, and the message-line counter.
 */
struct game_display_state_record {
    char dgroup_prefix[10];        /* the ten runtime bytes before the first C data object (gstate.h) */
    int chosen_rubble_glyph;       /* +0x0a: the level's rubble glyph word (0x4057A) */
    int panel_row;                 /* +0x0c: map rows shown above the message panel (catalog: view width, 0x4057C) */
    int panel_limit;               /* +0x0e: column limit for panel runs (catalog: view height, 0x4057E) */
    int column_steps[10];          /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];             /* +0x24: per-direction row deltas (0x40594) */
    char direction_ring[40];       /* +0x38: the direction ring pairs mapfeat walks (0x405A8) */
    char glyph_echo[12];           /* +0x60: one-character glyph/echo string; extent undetermined */
    int map_showing;               /* +0x6c: zero until the dungeon view is on screen (0x405DC) */
    char spare_state[0x92];        /* +0x6e: undetermined game-state bytes */
    void far *wipe_tile;           /* +0x100: the tile a cell is wiped with (0x40670) */
    void far *region_buffer;       /* +0x104: saved-region buffer for the scroll (0x40674) */
    void far *grid;                /* +0x108: the 100x50 map grid (0x40678) */
    char spare_pointer[4];         /* +0x10c: undetermined (0x4067C) */
    void far *wipe_image;          /* +0x110: (0x40680) */
    int view_top;                  /* +0x114: (0x40684) */
    int view_left;                 /* +0x116: (0x40686) */
    char spare_words[6];           /* +0x118: undetermined */
    int game_clock;                /* +0x11e: the turn counter (0x4068E) */
    int dungeon_level;             /* +0x120: "DunLev" (0x40690) */
    char spare_shown[0x17];        /* +0x122: shown corner (+0x129/+0x12b), event queue head (+0x131) */
    int message_line;              /* +0x139: which message line is next (0x406A9) */
};

extern int video_class;
#define display_constants \
    (*(struct display_constants_record far *) \
          ((unsigned char far *)&video_class - 2417U))
#define game_display_state \
    (*(struct game_display_state_record far *)QMAJIK_GAME_DATA_BASE)
#define message_panel_limit \
    (*(int far *)((unsigned char far *)&video_class - 2405U))

extern void putimage(int left, int top, void far *pattern, int border);
extern void getimage(int left, int top, int right, int bottom,
                         void far *pattern);
extern void moveto(int x, int y);
extern void draw_game_text(int color, char far *text);
extern int read_key_code(void);
extern int strlen(char far *text);
extern char far *strcpy(char far *destination, char far *source);
extern void play_sound_effect(int mode);
extern int rand(void);
extern char far shared_message_buffer[];
#define group_error_buffer shared_message_buffer
extern void sprintf(char far *destination, char far *format,
                               char far *name);
extern void getch(void);
extern void exit(int status);

/*
 * The mapall module's data block, landed by the linker at 0x409F0: the
 * corridor sub-direction table sits at its head (catalog
 * CORRIDOR_DIRECTIONS), the last printed width at +0x14 (0x40A04
 * LAST_WIDTH), and the "noMa" table-full pointer at +0x22 (0x40A12
 * NO_MORE_ATTACH_SLOTS).
 */
struct msgutil_state_record {
    int corridor_directions[10];   /* the direction each corridor segment sweeps, per dug direction (0x409F0) */
    int last_message_length;       /* how wide the last printed line came out (0x40A04) */
    char far *wall_message;        /* "You run into the wall!" */
    char far *door_closed_message; /* "The door is closed!" */
    char far *trap_message;        /* "A trap went off!" */
    char far *cell_group_error_message;        /* "noMa": no more attach slots (0x40A12) */
    char far *cell_object_group_error_message; /* "noMi" */
    char far *misc_group_error_message;        /* "noMm" */
    int reflection_template[10];   /* image the map walker's border-reflection table is copied from */
    char spare_data[10];           /* undetermined module data before the message texts */
};

#ifdef QMAJIK_NATIVE_DATA_MAP
#define fatal_text_one ((char near *)&nd001 + 76)
#define fatal_text_two ((char near *)&nd001 + 99)
#define fatal_text_three ((char near *)&nd001 + 119)
#define cell_group_error_text ((char near *)&nd001 + 136)
#define cell_object_group_error_text ((char near *)&nd001 + 141)
#define misc_group_error_text ((char near *)&nd001 + 146)
#define mapall_module_data (*(struct msgutil_state_record near *)&nd001)
#else
char fatal_text_one[] = "You run into the wall!";
char fatal_text_two[] = "The door is closed!";
char fatal_text_three[] = "A trap went off!";
char cell_group_error_text[] = "noMa";
char cell_object_group_error_text[] = "noMi";
char misc_group_error_text[] = "noMm";

struct msgutil_state_record mapall_module_data = {
    {0, 2, 3, 6, 1, 5, 9, 4, 7, 8},
    0,
    fatal_text_one,
    fatal_text_two,
    fatal_text_three,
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

    for (row = 0; row < 5; ++row) {
        for (column = 0; column < display_constants.run_limit; ++column) {
            putimage(display_constants.message_x * column +
                           display_constants.message_x,
                       (game_display_state.panel_row + 1) *
                               display_constants.char_height +
                           (display_constants.char_height / 2 + 5) * row,
                       game_display_state.wipe_tile, 0);
        }
    }
    game_display_state.message_line = 0;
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
                (game_display_state.panel_row + 1) *
                        display_constants.step_down +
                    (display_constants.char_height / 2 + 5) * 4);
            draw_game_text(display_constants.text_color,
                              "<spacebar for more>");
        } while (read_key_code() != 0x20);
        clear_message_area();
    } else {
        --game_display_state.message_line;
        getimage(0,
                     display_constants.char_height / 2 +
                         (game_display_state.panel_row + 1) *
                             display_constants.step_down + 5,
                     display_constants.step_across *
                         display_constants.region_squares,
                     (game_display_state.panel_row + 1) *
                             display_constants.step_down +
                         (display_constants.char_height / 2 + 5) * 5 - 2,
                     game_display_state.region_buffer);
        putimage(0,
                   (game_display_state.panel_row + 1) *
                       display_constants.step_down,
                   game_display_state.region_buffer, 0);
        length = mapall_module_data.last_message_length;
        if (display_constants.video_style == 2)
            length = length << 1;
        for (column = 0; column < length + 3; ++column) {
            putimage(display_constants.message_x * column +
                           display_constants.message_x,
                       (game_display_state.panel_row + 1) *
                               display_constants.step_down +
                           (display_constants.char_height / 2 + 5) * 4,
                       game_display_state.wipe_tile, 0);
        }
    }
    return 0;
}

/* Run the wipe tile across a panel line from the given cell to the run
   limit (MAJIK+0x0774E; the shims' draw_image_run). The 0x35-column
   style widens the run to 0x3e past the panel limit. */
int draw_image_run(int column, int row)
{
    register int index;
    register int limit;

    limit = display_constants.run_limit;
    if (game_display_state.panel_limit <= column &&
        display_constants.run_limit == 0x35)
        limit = 0x3e;
    for (index = 0; column * 2 + index < limit; ++index) {
        putimage(display_constants.step_across * column +
                       display_constants.message_x +
                       display_constants.message_x * index,
                   (display_constants.char_height / 2 + 5) * row,
                   game_display_state.wipe_tile, 0);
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
    char continuation[90];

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
        if (game_display_state.message_line == 4)
            scroll_message_area();
    } else if (game_display_state.message_line == 5) {
        scroll_message_area();
    }
    moveto(
        display_constants.message_x,
        (game_display_state.panel_row + 1) * display_constants.step_down +
            (display_constants.char_height / 2 + 5) *
                game_display_state.message_line);
    draw_game_text(display_constants.text_color, text);
    ++game_display_state.message_line;
    mapall_module_data.last_message_length = strlen(text);
    if (mapall_module_data.last_message_length >= message_panel_limit)
        mapall_module_data.last_message_length = message_panel_limit - 1;
    if (continuation[0] == '\0')
        return 0;
    if (display_constants.scroll_early != 0) {
        if (game_display_state.message_line == 4)
            scroll_message_area();
    } else if (game_display_state.message_line == 5) {
        scroll_message_area();
    }
    moveto(
        display_constants.message_x,
        (game_display_state.panel_row + 1) * display_constants.step_down +
            (display_constants.char_height / 2 + 5) *
                game_display_state.message_line);
    draw_game_text(display_constants.text_color, continuation);
    ++game_display_state.message_line;
    mapall_module_data.last_message_length = strlen(continuation);
    return 0;
}

/* Beep (sound effect 5) and show "You run into the wall!". */
int show_fatal_message_one(void)
{
    play_sound_effect(5);
    write_message_line(mapall_module_data.wall_message);
    return 0;
}

/* Beep (sound effect 5) and show "The door is closed!". */
int show_fatal_message_two(void)
{
    play_sound_effect(5);
    write_message_line(mapall_module_data.door_closed_message);
    return 0;
}

/* Show "A trap went off!", silently. */
int show_fatal_message_three(void)
{
    write_message_line(mapall_module_data.trap_message);
    return 0;
}

/* Play sound effect 1 and report a cursed, irremovable item; answers 1
   where the other messages answer 0. */
int show_generic_fatal_message(void)
{
    play_sound_effect(1);
    write_message_line("it's cursed and can't be removed");
    return 1;
}

/* The die roll everything draws from (MAJIK+0x07A53): 1..upper, and an
   upper of nought answers 1. */
int random_below(int upper)
{
    long value;

    if (upper == 0)
        return 1;
    value = rand();
    return (int)(value % upper) + 1;
}

/* A roll of the given width centred on base (MAJIK+0x07A8D). */
int centred_roll(int base, int width)
{
    return random_below(width) + base - width / 2;
}

/* Prepare a pool record (MAJIK+0x07AB3): fill the header words - kind
   at +0x08, strength at +0x10, magnitude at +0x12, tag at +0x0e,
   handler at +0x0a - and clear both chain links. */
int prepare_record(int far *record, int kind, int strength,
                     int magnitude, int tag, int handler)
{
    record[4] = kind;
    record[8] = strength;
    record[9] = magnitude;
    record[7] = tag;
    record[5] = handler;
    record[1] = 0;
    record[0] = 0;
    record[3] = 0;
    record[2] = 0;
    return 0;
}

/* The give-up path: print "PNC!-<marker>" through the shared buffer,
   wait for a key, and exit. */
int report_cell_group_failure(char far *name)
{
    sprintf(group_error_buffer, "PNC!-%s", name);
    write_message_line(group_error_buffer);
    getch();
    exit(1);
    return 0;
}
