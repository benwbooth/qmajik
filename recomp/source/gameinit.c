#define QMAJIK_TURBO_CALL_HEADER "gicall.h"
#include "qapi.h"
#include "qconst.h"
#include "maptypes.h"
#include "events.h"
#include "poolmem.h"
#include "gstate.h"
/* Whole-game storage and subsystem initialization recovered from MAJIK.EXE. */


/*
 * Initialized globals at offsets 10..35 of the original D40570 data group.
 * Keeping these fields together preserves Turbo C's original declaration
 * order: the chosen rubble glyph and the view dimensions are followed by
 * the column-direction table (the row table opens movement_and_startup_data).
 */
game_initialization_data gameinit_data_prefix = {
    QMAJIK_RUBBLE_GLYPH,
    QMAJIK_VIEW_COLUMNS,
    QMAJIK_VIEW_ROWS,
    {0, 1, 1, 1, 0, 0, 0, -1, -1, -1}
};

#include "INITDATA.C"

/* Historical external names recovered from the linked call/data targets;
   the fragment manifests still reference them, so the aliases stay. */
#define allocate_game_storage farmalloc
#define gameinit_out_of_memory out_of_memory_exit
#define initialize_game_buffer clear_bytes
#define initialize_graphics_runtime delay
#define initialize_terminal_state initialize_graphics_resources
#define initialize_world_tables cleardevice
#define query_runtime_mode time
#define apply_runtime_mode srand
#define initialize_local_runtime clear_terrain_grid
#define initialize_terminal_resources run_modal_wait
#define initialize_terminal_devices show_title_information
#define query_option_state getgraphmode
#define apply_option_state setbkcolor
#define initialize_external_world setup_new_game
#define configure_initial_level initialize_level
#define create_initial_world create_event_record
#define process_world_level dispatch_deferred_events
#define update_world_level run_phase_turns
#define finish_world_level advance_calendar_clock

/* View of the cell_list_data_base list-table region at image 0x40AC0: the three
   tables the grid entries index (recomp/NAMING-catalog.md section 9). */
typedef struct gameinit_list_tables {
    unsigned char bytes_before_tables[QMAJIK_DGROUP_PREFIX_BYTES];
    void far * far *floor_lists;     /* 0x40ACA: 300 slots */
    void far * far *creature_lists;  /* 0x40ACE: 65 slots */
    void far * far *record_lists;    /* 0x40AD2: 1000 slots */
} gameinit_list_tables;

/* View of item_definition_data reaching the kind name slots at image 0x44D1A:
   forty-byte name blocks for kinds 9..0x28. */
typedef struct gameinit_item_name_storage {
    unsigned char bytes_before_name_slots[
        QMAJIK_ITEM_NAME_STORAGE_PREFIX_BYTES];
    void far *name_slots[QMAJIK_ITEM_KIND_SLOT_COUNT];
} gameinit_item_name_storage;

/* View reaching the presentation context's video class at 0x522B1. */
typedef struct gameinit_display_configuration {
    unsigned char bytes_before_video_class[QMAJIK_DISPLAY_SETUP_PREFIX_BYTES];
    int video_class;                       /* 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
} gameinit_display_configuration;

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
#define gameinit_options                                            \
    (*(gameinit_display_configuration far *)                         \
         ((unsigned char far *)&video_class -                        \
          QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define gameinit_lists \
    (*(gameinit_list_tables far *) \
          ((unsigned char far *)&floor_list_table - \
           QMAJIK_DGROUP_PREFIX_BYTES))
#define gameinit_item_names \
    (*(gameinit_item_name_storage far *) \
          ((unsigned char far *)&item_definition_data - QMAJIK_DGROUP_PREFIX_BYTES))

#define gameinit_view_columns (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_COLUMNS_OFFSET))
#define gameinit_view_rows (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_ROWS_OFFSET))
#define gameinit_map_showing (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_MAP_SHOWING_OFFSET))
#define gameinit_spare_event_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SPARE_EVENT_COUNT_OFFSET))
#define gameinit_grid (*(qmajik_map_row far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GRID_POINTER_OFFSET))
#define gameinit_scroll_margin (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SCROLL_MARGIN_OFFSET))
#define gameinit_game_clock (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GAME_CLOCK_OFFSET))
#define gameinit_dungeon_level (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_DUNGEON_LEVEL_OFFSET))
#define gameinit_spare_event_offset (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SPARE_EVENT_OFFSET_WORD_OFFSET))
#define gameinit_spare_event_segment (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SPARE_EVENT_SEGMENT_WORD_OFFSET))
#define gameinit_reserved_startup_word (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_RESERVED_STARTUP_WORD_OFFSET))
#define gameinit_event_queue (*(long near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
#define gameinit_active_actor (*(long near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_ACTIVE_ACTOR_OFFSET))
#define gameinit_message_line (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_MESSAGE_LINE_OFFSET))
#define gameinit_terrain (*(qmajik_display_row far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))
#define gameinit_creature_list (*(long near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_CREATURE_LIST_OFFSET))
#define gameinit_hero (*(long near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_HERO_POINTER_OFFSET))

/* Program entry: allocates the grid, the terrain grid, the three list
   tables, and the kind name slots; clears every pool counter and list
   head; brings up graphics and the title; then builds level 75 and
   spins the game loop -- events due this tick, the phase turns, the
   calendar. */
#ifdef __clang__
int main(void)
#else
void main(void)
#endif
{
    int update_result;
    register int row;
    register int column;

    /* 100 x 50 grid of 8-byte entries. */
    gameinit_grid = (qmajik_map_row far *)
        allocate_game_storage(QMAJIK_MAP_STORAGE_BYTES);
    if (gameinit_grid == 0)
        gameinit_out_of_memory();

    for (row = 0; row < QMAJIK_MAP_ROWS; row++) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; column++) {
            gameinit_grid[row][column].creature = 0;
            gameinit_grid[row][column].floor_list = 0;
            gameinit_grid[row][column].record_list = 0;
            gameinit_grid[row][column].terrain = 0;
        }
    }

    /* 100 x 50 terrain cells of glyph + flags. */
    gameinit_terrain =
        (qmajik_display_row far *)
            allocate_game_storage(QMAJIK_TERRAIN_STORAGE_BYTES);
    if (gameinit_terrain == 0)
        gameinit_out_of_memory();

    for (row = 0; row < QMAJIK_MAP_ROWS; row++) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; column++) {
            gameinit_terrain[row][column].glyph = ' ';
            gameinit_terrain[row][column].flags = 0;
        }
    }

    /* The three list tables: 300 floor, 65 creature, 1000 record slots. */
    gameinit_lists.floor_lists = (void far * far *)allocate_game_storage(
        QMAJIK_FLOOR_LIST_TABLE_CAPACITY * QMAJIK_FAR_POINTER_BYTES);
    if (gameinit_lists.floor_lists == 0)
        gameinit_out_of_memory();
    for (row = 0; row < QMAJIK_FLOOR_LIST_TABLE_CAPACITY; row++)
        gameinit_lists.floor_lists[row] = 0;

    gameinit_lists.creature_lists = (void far * far *)allocate_game_storage(
        QMAJIK_CREATURE_LIST_TABLE_CAPACITY * QMAJIK_FAR_POINTER_BYTES);
    if (gameinit_lists.creature_lists == 0)
        gameinit_out_of_memory();
    for (row = 0; row < QMAJIK_CREATURE_LIST_TABLE_CAPACITY; row++)
        gameinit_lists.creature_lists[row] = 0;

    gameinit_lists.record_lists = (void far * far *)allocate_game_storage(
        QMAJIK_RECORD_LIST_TABLE_CAPACITY * QMAJIK_FAR_POINTER_BYTES);
    if (gameinit_lists.record_lists == 0)
        gameinit_out_of_memory();
    for (row = 0; row < QMAJIK_RECORD_LIST_TABLE_CAPACITY; row++)
        gameinit_lists.record_lists[row] = 0;

    /* Forty-byte name blocks for every named item-kind slot. */
    for (row = QMAJIK_FIRST_NAMED_ITEM_KIND;
         row < QMAJIK_ITEM_KIND_SLOT_COUNT; row++) {
        gameinit_item_names.name_slots[row] =
            allocate_game_storage((long)QMAJIK_ITEM_NAME_BYTES);
        initialize_game_buffer(gameinit_item_names.name_slots[row],
                               QMAJIK_ITEM_NAME_BYTES);
    }

    initialize_graphics_runtime(QMAJIK_STARTUP_DELAY_MILLISECONDS);
    gameinit_reserved_startup_word = 0;
    spare_record_count = 0;
    spare_item_count = 0;
    spare_creature_count = 0;
    gameinit_spare_event_count = 0;
    freed_record_count = 0;
    released_item_count = 0;
    released_creature_count = 0;
    common_allocated_count = 0;
    item_record_allocated_count = 0;
    large_record_allocated_count = 0;
    spare_record_head = 0L;
    spare_item_head = 0L;
    spare_creature_head = 0L;
    freed_record_head = 0L;
    released_item_head = 0L;
    released_creature_head = 0L;
    saved_bundle_count = 0;
    gameinit_spare_event_segment = 0;
    gameinit_spare_event_offset = 0;
    gameinit_event_queue = 0L;
    gameinit_creature_list = 0L;
    gameinit_hero = 0L;
    gameinit_view_columns = QMAJIK_VIEW_COLUMNS;
    gameinit_view_rows = QMAJIK_VIEW_ROWS;
    gameinit_scroll_margin = QMAJIK_INITIAL_SCROLL_MARGIN;

    initialize_terminal_state();
    initialize_world_tables();
    apply_runtime_mode(query_runtime_mode(0, 0));   /* srand(time(NULL)) */
    initialize_local_runtime();
    initialize_terminal_resources();
    initialize_terminal_devices();

    gameinit_game_clock = 0;
    gameinit_message_line = 0;
    gameinit_dungeon_level = QMAJIK_INITIAL_DUNGEON_LEVEL;
    gameinit_map_showing = 0;
    /* On EGA/VGA (video class 1) in graphics modes 1 or 2, pick a blue
       background before the title. */
    if (gameinit_options.video_class == QMAJIK_EGA_VGA_VIDEO_CLASS) {
        if (query_option_state() == QMAJIK_FIRST_COLOUR_GRAPHICS_MODE ||
            query_option_state() == QMAJIK_SECOND_COLOUR_GRAPHICS_MODE)
            apply_option_state(QMAJIK_TITLE_BACKGROUND_COLOUR);
    }
    initialize_external_world();
    apply_option_state(0);
    /* initialize_level ignores the pushed arguments. */
    configure_initial_level(gameinit_dungeon_level, 0);
    /* Schedule the initial world event five thousand ticks out (the argument list
       reproduces the original push sequence; create_event_record reads
       seven parameters). */
    create_initial_world(0, 0, 0, 0, 0, 0, 0,
                         QMAJIK_INITIAL_WORLD_EVENT_DELAY,
                         QMAJIK_INITIAL_WORLD_EVENT_KIND, 0);
    gameinit_map_showing = 1;

    for (;;) {
        process_world_level(gameinit_game_clock);
        update_result = update_world_level(gameinit_game_clock);
        gameinit_game_clock++;
        finish_world_level(gameinit_game_clock);
    }
}

/* ---- level setup and initialization wrappers in the historical segment ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Contiguous standard-frame initialization modules. */

unsigned char level_message_data_prefix = 0;

#include "levelini.c"
#include "initfar.c"
unsigned char out_of_memory_message_prefix = 'n';

/* ---- phase, direction, and perception modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* First contiguous default-frame initialization-module run. */

#include "INITTEXT.C"

#include "phasetur.c"
#include "dirall.c"
#include "actsee.c"

/* ---- terrain-grid clearing leaf ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

unsigned char terrain_leaf_data_prefix[2] = {0, 'p'};

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "mapleaf.c"

/* ---- view, list, and event-queue modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Middle contiguous default-frame initialization-module run. */

unsigned char view_and_list_data_prefix[2] = {'e', '1'};

struct list_record;

#define QMAJIK_CANONICAL_EVENT_DECLS 1

#include "viewall.c"
#include "listhead.c"
#include "varfind.c"
#include "listleaf.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "evcreat.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "eventadd.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "evalloc.c"

/* ---- event removal, chain maintenance, and dispatch modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Original wide-link, removal, and deferred-event translation unit. */

unsigned char event_chain_data_prefix[2] = {0, 0};

#define QMAJIK_CHAIN_TRANSLATION_UNIT
#include "eventrm.c"
#undef QMAJIK_PART
#include "ptrmask.c"
#undef QMAJIK_PART
#include "markgrid.c"
#undef QMAJIK_PART
#include "remchain.c"
#include "unlrun.c"
#include "actchain.c"
#include "eventdsp.c"

/* ---- input and creature-walk modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Final contiguous default-frame initialization-module run. */

#include "input.c"
#define effect_holder walk_effect_holder
#include "actwalk.c"
#undef effect_holder
