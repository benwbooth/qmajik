#ifndef QMAJIK_GAMESTATE_H
#define QMAJIK_GAMESTATE_H

#include "qconst.h"
#include "maptypes.h"
#include "actors.h"

/* Shared DGROUP-base recovery for the source recovered from MAJIK.EXE. */

typedef struct qmajik_direction_turn {
    int left_turn;
    int right_turn;
} qmajik_direction_turn;

/* The two-byte draw-through glyph buffer is also passed by value to the
   blink helper, so retain byte-string and word views of the same storage. */
typedef union qmajik_glyph_echo {
    unsigned int word;
    unsigned char bytes[QMAJIK_GLYPH_ECHO_BYTES];
} qmajik_glyph_echo;

/* A far pointer can also be cleared a word at a time by startup code. */
typedef union qmajik_far_pointer_value {
    void far *pointer;
    struct {
        unsigned int offset;
        unsigned int segment;
    } words;
} qmajik_far_pointer_value;

/* The first initialized object in DGROUP owns the view dimensions and the
   column half of the direction table. */
typedef struct qmajik_game_initialization_data {
    int chosen_rubble_glyph;
    int view_width;
    int view_height;
    int direction_columns[QMAJIK_DIRECTION_TABLE_ENTRIES];
} game_initialization_data;

/* Pointers to the thirty-six help lines displayed by the command-summary
   screen.  These are named fields because their order is part of the
   original initialized-data image, while their meanings are not numeric. */
typedef struct qmajik_startup_command_catalog {
    char far *arrow_keys;
    char far *quit;
    char far *pick_up;
    char far *cast;
    char far *inventory;
    char far *put_in_pack;
    char far *get_from_pack;
    char far *wear;
    char far *take_off;
    char far *quaff;
    char far *zap;
    char far *eat;
    char far *run;
    char far *wait;
    char far *help;
    char far *operate;
    char far *move_map;
    char far *center_screen;
    char far *yell;
    char far *options;
    char far *equipment;
    char far *drop;
    char far *throw_item;
    char far *examine;
    char far *search;
    char far *bash;
    char far *go_downstairs;
    char far *go_upstairs;
    char far *parley;
    char far *disarm;
    char far *kick;
    char far *jump;
    char far *name;
    char far *commune;
    char far *weight;
    char far *status;
} qmajik_startup_command_catalog;

/* Mutable game state that follows the startup help pointers.  A few bytes
   remain named as state/scratch rather than guessed gameplay fields, but no
   pointer or scalar is hidden inside an anonymous serialized byte array. */
typedef struct qmajik_runtime_game_state {
    int spare_event_count;
    void far *view_run_image;
    void far *view_region_buffer;
    qmajik_map_row far *grid;
    void far *reserved_runtime_pointer;
    void far *view_wipe_image;
    int view_top;
    int view_left;
    unsigned char view_transition_state[4];
    int scroll_margin;
    int game_clock;
    int dungeon_level;
    unsigned char event_allocator_state;
    qmajik_far_pointer_value spare_event;
    int reserved_startup_word;
    int shown_top;
    int shown_left;
    unsigned char event_queue_state[QMAJIK_EVENT_QUEUE_STATE_BYTES];
    void far *event_queue;
    qmajik_actor far *focus_actor;
    int message_line;
    qmajik_display_row far *screen_cells;
    qmajik_actor far *creature_list;
    qmajik_actor far *hero;
} qmajik_runtime_game_state;

/* The initialized object beginning with the row-direction table. */
typedef struct qmajik_startup_data {
    int direction_rows[QMAJIK_DIRECTION_TABLE_ENTRIES];
    qmajik_direction_turn direction_turns[QMAJIK_DIRECTION_TABLE_ENTRIES];
    qmajik_glyph_echo glyph_echo;
    int calendar_ticks;
    int calendar_hour;
    int calendar_day;
    int calendar_month;
    int calendar_year;
    int map_showing;
    qmajik_startup_command_catalog commands;
    qmajik_runtime_game_state runtime;
} qmajik_startup_data;

/*
 * The original DGROUP begins ten bytes before its first C data object.
 * Anchor ordinary C references to that real object, then recover the group
 * base with pointer arithmetic so Turbo C emits the original field offsets.
 * A native process has no linker-created DGROUP, so the SDL host supplies a
 * contiguous backing region instead.  Keeping that choice here means every
 * recovered translation unit still observes the same historical offsets.
 */
extern game_initialization_data gameinit_data_prefix;
extern qmajik_startup_data movement_and_startup_data;
#ifdef QMAJIK_MODERN
extern unsigned char qmajik_modern_game_data[65536];
#define QMAJIK_GAME_DATA_BASE qmajik_modern_game_data
#else
#define QMAJIK_GAME_DATA_BASE \
    ((unsigned char near *)&gameinit_data_prefix - 10U)
#endif
#define QMAJIK_GAME_DATA_ADDRESS(offset) \
    (QMAJIK_GAME_DATA_BASE + (offset))

/*
 * Canonical byte-aligned view of the shared game-state prefix at DGROUP
 * 0x40570 (NAMING-catalog.md section 11).  Recovered fragments may still
 * use narrower typed views when they need a concrete grid or actor type,
 * but code that only reads these common fields should use this definition
 * instead of declaring another copy of the layout.
 */
typedef struct qmajik_game_state_record {
    unsigned char dgroup_prefix[QMAJIK_DGROUP_PREFIX_BYTES];
    unsigned int chosen_rubble_glyph;
    int view_columns;
    int view_rows;
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];
    /* Numpad direction reached by turning 45 degrees left or right. */
    qmajik_direction_turn direction_turns[QMAJIK_DIRECTION_TABLE_ENTRIES];
    qmajik_glyph_echo glyph_echo;
    int calendar_ticks;
    int calendar_hour;
    int calendar_day;
    int calendar_month;
    int calendar_year;
    int map_showing;
    char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES];
    void far *view_run_image;
    void far *view_region_buffer;
    qmajik_map_row far *grid;
    void far *reserved_runtime_pointer;
    void far *view_wipe_image;
    int view_top;
    int view_left;
    char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES];
    int game_clock;
    int dungeon_level;
    char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES];
    int shown_top;
    int shown_left;
    char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];
    void far *event_queue;
    qmajik_actor far *focus_actor;
    int message_line;
    qmajik_display_row far *screen_cells;
    qmajik_actor far *creature_list;
    qmajik_actor far *hero;
} qmajik_game_state_record;

#define shared_game_state \
    (*(struct qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)

#endif
