#ifndef QMAJIK_GAMESTATE_H
#define QMAJIK_GAMESTATE_H

#include "qconst.h"
#include "maptypes.h"
#include "actors.h"
#include "events.h"

/* Shared DGROUP-base recovery for the source recovered from MAJIK.EXE. */

typedef struct qmajik_direction_turn {
    int left_turn;
    int right_turn;
} qmajik_direction_turn;

typedef struct qmajik_glyph_text_parts {
    char character;
    char terminator;
} qmajik_glyph_text_parts;

/* The draw-through glyph is both a terminated one-character string and the
   packed character/attribute word accepted by the blink helper. */
typedef union qmajik_glyph_echo {
    unsigned int word;
    char text[QMAJIK_GLYPH_ECHO_BYTES];
    qmajik_glyph_text_parts parts;
} qmajik_glyph_echo;

/* Pointers to the thirty-six help lines displayed by the command-summary
   screen.  These are named fields because their order is part of the
   original initialized-data image, while their meanings are not numeric. */
typedef struct qmajik_startup_command_names {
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
} qmajik_startup_command_names;

typedef union qmajik_startup_command_catalog {
    qmajik_startup_command_names named;
    char far *help_lines[36];
} qmajik_startup_command_catalog;

/* Canonical shared game state.  It is one ordinary C object on both targets:
   Turbo C gives its pointers the original four-byte far representation,
   while native compilers give those same semantic fields host pointers. */
typedef struct qmajik_game_state_record {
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
    qmajik_startup_command_catalog commands;
    int free_event_count;
    void far *view_run_image;
    void far *view_region_buffer;
    qmajik_map_grid_row far *grid;
    void far *reserved_runtime_pointer;
    void far *view_wipe_image;
    int view_top;
    int view_left;
    char view_transition_state[4];
    int scroll_margin;
    int game_clock;
    int dungeon_level;
    unsigned char event_allocator_state;
    qmajik_event_record far *free_event_head;
    int reserved_startup_word;
    int shown_top;
    int shown_left;
    char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];
    qmajik_event_record far *event_queue;
    qmajik_actor far *focus_actor;
    int message_line;
    qmajik_display_grid_row far *screen_cells;
    qmajik_actor far *creature_list;
    qmajik_actor far *hero;
} qmajik_game_state_record;

extern qmajik_game_state_record shared_game_state;

#endif
