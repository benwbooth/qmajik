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

/* ===== Begin inlined source: INITDATA.C ===== */
/* Relocation-aware movement and startup data recovered from MAJIK.EXE. */
/* Byte literals serialize the original data image; pointer-slot ordinals
   are stable evidence labels, and every pointer remains a linker fixup. */
typedef struct movement_and_startup_data_layout
    movement_and_startup_data_layout;
extern movement_and_startup_data_layout movement_and_startup_data;
#include "inittext.h"
struct movement_and_startup_data_layout {
    unsigned char serialized_bytes_0000[74];
    void far *relocated_pointer_0001;
    void far *relocated_pointer_0002;
    void far *relocated_pointer_0003;
    void far *relocated_pointer_0004;
    void far *relocated_pointer_0005;
    void far *relocated_pointer_0006;
    void far *relocated_pointer_0007;
    void far *relocated_pointer_0008;
    void far *relocated_pointer_0009;
    void far *relocated_pointer_0010;
    void far *relocated_pointer_0011;
    void far *relocated_pointer_0012;
    void far *relocated_pointer_0013;
    void far *relocated_pointer_0014;
    void far *relocated_pointer_0015;
    void far *relocated_pointer_0016;
    void far *relocated_pointer_0017;
    void far *relocated_pointer_0018;
    void far *relocated_pointer_0019;
    void far *relocated_pointer_0020;
    void far *relocated_pointer_0021;
    void far *relocated_pointer_0022;
    void far *relocated_pointer_0023;
    void far *relocated_pointer_0024;
    void far *relocated_pointer_0025;
    void far *relocated_pointer_0026;
    void far *relocated_pointer_0027;
    void far *relocated_pointer_0028;
    void far *relocated_pointer_0029;
    void far *relocated_pointer_0030;
    void far *relocated_pointer_0031;
    void far *relocated_pointer_0032;
    void far *relocated_pointer_0033;
    void far *relocated_pointer_0034;
    void far *relocated_pointer_0035;
    void far *relocated_pointer_0036;
    unsigned char serialized_bytes_0037[72];
};
movement_and_startup_data_layout movement_and_startup_data = {
    {
        0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x01, 0x00, 0xff, 0xff, 0x00, 0x00, 0x01, 0x00, 0xff, 0xff,
        0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x04, 0x00, 0x03, 0x00, 0x01, 0x00,
        0x06, 0x00, 0x02, 0x00, 0x01, 0x00, 0x07, 0x00, 0x05, 0x00, 0x05, 0x00, 0x09, 0x00, 0x03, 0x00,
        0x04, 0x00, 0x08, 0x00, 0x07, 0x00, 0x09, 0x00, 0x08, 0x00, 0x06, 0x00, 0x00, 0x00, 0x0a, 0x00,
        0x17, 0x00, 0x0e, 0x00, 0x00, 0x00, 0xe8, 0x03, 0x00, 0x00,
    },
    (void far *)((unsigned char far *)&startup_message_data + 0x87),
    (void far *)((unsigned char far *)&startup_message_data + 0x9f),
    (void far *)((unsigned char far *)&startup_message_data + 0xa6),
    (void far *)((unsigned char far *)&startup_message_data + 0xaf),
    (void far *)((unsigned char far *)&startup_message_data + 0xb6),
    (void far *)((unsigned char far *)&startup_message_data + 0xc7),
    (void far *)((unsigned char far *)&startup_message_data + 0xd5),
    (void far *)((unsigned char far *)&startup_message_data + 0xe5),
    (void far *)((unsigned char far *)&startup_message_data + 0xec),
    (void far *)((unsigned char far *)&startup_message_data + 0xf6),
    (void far *)((unsigned char far *)&startup_message_data + 0xfe),
    (void far *)((unsigned char far *)&startup_message_data + 0x104),
    (void far *)((unsigned char far *)&startup_message_data + 0x10a),
    (void far *)((unsigned char far *)&startup_message_data + 0x110),
    (void far *)((unsigned char far *)&startup_message_data + 0x118),
    (void far *)((unsigned char far *)&startup_message_data + 0x120),
    (void far *)((unsigned char far *)&startup_message_data + 0x13f),
    (void far *)((unsigned char far *)&startup_message_data + 0x157),
    (void far *)((unsigned char far *)&startup_message_data + 0x172),
    (void far *)((unsigned char far *)&startup_message_data + 0x182),
    (void far *)((unsigned char far *)&startup_message_data + 0x195),
    (void far *)((unsigned char far *)&startup_message_data + 0x1a6),
    (void far *)((unsigned char far *)&startup_message_data + 0x1ad),
    (void far *)((unsigned char far *)&startup_message_data + 0x1b5),
    (void far *)((unsigned char far *)&startup_message_data + 0x1c8),
    (void far *)((unsigned char far *)&startup_message_data + 0x1d1),
    (void far *)((unsigned char far *)&startup_message_data + 0x1d8),
    (void far *)((unsigned char far *)&startup_message_data + 0x1ea),
    (void far *)((unsigned char far *)&startup_message_data + 0x1fa),
    (void far *)((unsigned char far *)&startup_message_data + 0x208),
    (void far *)((unsigned char far *)&startup_message_data + 0x216),
    (void far *)((unsigned char far *)&startup_message_data + 0x21d),
    (void far *)((unsigned char far *)&startup_message_data + 0x224),
    (void far *)((unsigned char far *)&startup_message_data + 0x23b),
    (void far *)((unsigned char far *)&startup_message_data + 0x24f),
    (void far *)((unsigned char far *)&startup_message_data + 0x25e),
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
};
/* ===== End inlined source: INITDATA.C ===== */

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
QMAJIK_MAIN_RETURN main(void)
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
    /* Schedule the initial world event five thousand ticks out. */
    create_initial_world(0, (void far *)0, (void far *)0, (void far *)0,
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

/* ===== Begin inlined source: levelini.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Per-level world and display initialization recovered from MAJIK.EXE (MAJIK+0x4657). */

enum qmajik_level_view_rule {
    QMAJIK_LEVEL_VIEW_ROW_MARGIN = 12,
    QMAJIK_LEVEL_VIEW_COLUMN_MARGIN = 8,
    QMAJIK_LEVEL_REDRAW_MODE = 1
};

#define current_actor \
    (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_HERO_POINTER_OFFSET))
#define display_updates_enabled \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_MAP_SHOWING_OFFSET))
#define level_scroll_margin \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SCROLL_MARGIN_OFFSET))
#define level_view_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_TOP_OFFSET))
#define level_view_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_LEFT_OFFSET))


static char deep_dungeon_message[] = "you are deep in the dungeon";

/* initialize_level (MAJIK+0x4657): clears the screen and terrain grid,
   generates the level map with display updates off, then recentres the
   view on the hero (twelve rows and eight columns of margin), redraws
   it, and spawns the level's effects. */
int initialize_level(int unused_level, int unused_entrance)
{
    register int saved_display_updates;

    cleardevice();
    draw_dungeon_level_heading();
    refresh_creature_panel(current_actor);
    saved_display_updates = display_updates_enabled;
    display_updates_enabled = 0;
    clear_terrain_grid();
    generate_level_map();
    replant_party(0, 0);
    draw_dungeon_level_heading();
    write_message_line(deep_dungeon_message);

    level_scroll_margin = QMAJIK_INITIAL_SCROLL_MARGIN;
    level_view_top = current_actor->row - QMAJIK_LEVEL_VIEW_ROW_MARGIN;
    level_view_top = clamp_panel_column(level_view_top);
    level_view_left = current_actor->column - QMAJIK_LEVEL_VIEW_COLUMN_MARGIN;
    level_view_left = clamp_panel_row(level_view_left);
    redraw_map_viewport(level_view_top, level_view_left,
                        QMAJIK_LEVEL_REDRAW_MODE);
    ensure_level_events();
    refresh_actor_view_edges(current_actor);
    display_updates_enabled = saved_display_updates;
    return 0;
}
/* ===== End inlined source: levelini.c ===== */
/* ===== Begin inlined source: initfar.c ===== */
/* gamewrap.c leaves compiled in the C041D segment frame, recovered from MAJIK.EXE. */
/* Initialization-segment out-of-memory shutdown wrapper. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
/* ===== Begin inlined source: gamewrap.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Small far-call wrappers and their messages recovered from MAJIK.EXE. */
#include <stdio.h>

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#define out_of_memory_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(355))
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_in_pit_message[] = "you are still stuck in the pit";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char trap_door_escape_message[] = "you almost fall through a trap door!";
#else
extern char trap_door_escape_message[];
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
/* The out-of-memory bailout (MAJIK+0x04716, catalog 17 OUT_OF_MEMORY):
   shut the graphics driver down, print "no memory", and exit. */
void out_of_memory_exit(void)
{
    cleardevice();
    closegraph();
    restorecrtmode();
    printf(out_of_memory_message);
    exit(1);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Trap-door near miss: play sound 6 and announce the escape. */
int select_mode_six_and_show_text(void)
{
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
    write_message_line(trap_door_escape_message);
    return 1;
}
#endif
#endif

#if (!defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS) && \
    (!defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY)
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define current_action \
    (*(qmajik_actor far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Definition-handler wrapper: replace the unused target with the acting
   creature and forward the item to the summoning trap. */
int apply_current_action_pair(void far *unused_target,
                              qmajik_item far *item)
{
    spawn_timed_context_effect(current_action, item);
    return 1;
}
#endif
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* Expiry pair for a light record: apply the light change, then detach
   and free the record's run (unlink.c signature: owner, run head). */
int apply_two_operations(void far *owner, void far *run)
{
    apply_light(owner, run);
    detach_and_free_object_run(owner, run);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Pit handler: announce the creature is still stuck and charge it a
   full move's worth of banked turn credit (it loses the turn). */
int accumulate_record_value(qmajik_actor far *record,
                            void far *unused_context)
{
    write_message_line(still_in_pit_message);
    record->stored_moves += pace_after_effects(record);
    return 1;
}
#endif
/* ===== End inlined source: gamewrap.c ===== */
/* ===== End inlined source: initfar.c ===== */
unsigned char out_of_memory_message_prefix = 'n';

/* ---- phase, direction, and perception modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* First contiguous default-frame initialization-module run. */

/* ===== Begin inlined source: INITTEXT.C ===== */
/* Serialized startup-message data recovered from MAJIK.EXE. */
/* Hexadecimal is retained here to expose the original byte image. */
#include "inittext.h"
startup_message_data_layout startup_message_data = {
    {
        0x6f, 0x20, 0x6d, 0x65, 0x6d, 0x6f, 0x72, 0x79, 0x00, 0x6d, 0x6f, 0x6e, 0x63, 0x6c, 0x6f, 0x63,
        0x6b, 0x20, 0x6e, 0x6f, 0x74, 0x20, 0x69, 0x6e, 0x63, 0x64, 0x00, 0x69, 0x74, 0x20, 0x63, 0x61,
        0x6e, 0x6e, 0x6f, 0x74, 0x20, 0x68, 0x65, 0x61, 0x72, 0x20, 0x79, 0x6f, 0x75, 0x72, 0x20, 0x66,
        0x65, 0x65, 0x74, 0x00, 0x79, 0x6f, 0x75, 0x72, 0x20, 0x66, 0x6f, 0x6f, 0x74, 0x73, 0x74, 0x65,
        0x70, 0x73, 0x20, 0x61, 0x77, 0x6f, 0x6b, 0x65, 0x20, 0x74, 0x68, 0x65, 0x20, 0x6d, 0x6f, 0x6e,
        0x73, 0x74, 0x65, 0x72, 0x00, 0x74, 0x68, 0x65, 0x20, 0x00, 0x20, 0x73, 0x65, 0x65, 0x73, 0x20,
        0x79, 0x6f, 0x75, 0x2e, 0x00, 0x20, 0x2d, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6b, 0x65, 0x20, 0x3c,
        0x52, 0x45, 0x54, 0x55, 0x52, 0x4e, 0x3e, 0x20, 0x74, 0x6f, 0x20, 0x63, 0x6f, 0x6e, 0x74, 0x69,
        0x6e, 0x75, 0x65, 0x20, 0x2d, 0x20, 0x00, 0x61, 0x72, 0x72, 0x6f, 0x77, 0x6b, 0x65, 0x79, 0x73,
        0x20, 0x2d, 0x20, 0x74, 0x61, 0x6b, 0x65, 0x20, 0x61, 0x20, 0x73, 0x74, 0x65, 0x70, 0x00, 0x28,
        0x51, 0x29, 0x75, 0x69, 0x74, 0x00, 0x28, 0x70, 0x29, 0x69, 0x63, 0x6b, 0x75, 0x70, 0x00, 0x28,
        0x63, 0x29, 0x61, 0x73, 0x74, 0x00, 0x28, 0x69, 0x29, 0x6e, 0x76, 0x65, 0x6e, 0x74, 0x6f, 0x72,
        0x79, 0x20, 0x6c, 0x69, 0x73, 0x74, 0x00, 0x28, 0x50, 0x29, 0x75, 0x74, 0x20, 0x69, 0x6e, 0x20,
        0x70, 0x61, 0x63, 0x6b, 0x00, 0x28, 0x67, 0x29, 0x65, 0x74, 0x20, 0x66, 0x72, 0x6f, 0x6d, 0x20,
        0x70, 0x61, 0x63, 0x6b, 0x00, 0x28, 0x77, 0x29, 0x65, 0x61, 0x72, 0x00, 0x28, 0x54, 0x29, 0x61,
        0x6b, 0x65, 0x6f, 0x66, 0x66, 0x00, 0x28, 0x71, 0x29, 0x75, 0x61, 0x66, 0x66, 0x00, 0x28, 0x7a,
        0x29, 0x61, 0x70, 0x00, 0x28, 0x45, 0x29, 0x61, 0x74, 0x00, 0x28, 0x72, 0x29, 0x75, 0x6e, 0x00,
        0x28, 0x2e, 0x29, 0x77, 0x61, 0x69, 0x74, 0x00, 0x28, 0x3f, 0x29, 0x68, 0x65, 0x6c, 0x70, 0x00,
        0x28, 0x6f, 0x29, 0x70, 0x65, 0x72, 0x61, 0x74, 0x65, 0x20, 0x49, 0x74, 0x65, 0x6d, 0x28, 0x64,
        0x6f, 0x6f, 0x72, 0x2f, 0x63, 0x68, 0x65, 0x73, 0x74, 0x2f, 0x65, 0x74, 0x63, 0x29, 0x00, 0x28,
        0x73, 0x68, 0x69, 0x66, 0x74, 0x20, 0x61, 0x72, 0x72, 0x6f, 0x77, 0x73, 0x29, 0x20, 0x6d, 0x6f,
        0x76, 0x65, 0x20, 0x4d, 0x61, 0x70, 0x00, 0x28, 0x49, 0x4e, 0x53, 0x45, 0x52, 0x54, 0x20, 0x4b,
        0x45, 0x59, 0x29, 0x20, 0x63, 0x65, 0x6e, 0x74, 0x65, 0x72, 0x20, 0x73, 0x63, 0x72, 0x65, 0x65,
        0x6e, 0x00, 0x28, 0x59, 0x29, 0x65, 0x6c, 0x6c, 0x20, 0x61, 0x74, 0x20, 0x54, 0x61, 0x6d, 0x65,
        0x64, 0x00, 0x28, 0x4f, 0x29, 0x70, 0x74, 0x69, 0x6f, 0x6e, 0x20, 0x73, 0x65, 0x6c, 0x65, 0x63,
        0x74, 0x69, 0x6f, 0x6e, 0x00, 0x28, 0x65, 0x29, 0x71, 0x75, 0x69, 0x70, 0x6d, 0x65, 0x6e, 0x74,
        0x20, 0x6c, 0x69, 0x73, 0x74, 0x00, 0x28, 0x64, 0x29, 0x72, 0x6f, 0x70, 0x00, 0x28, 0x74, 0x29,
        0x68, 0x72, 0x6f, 0x77, 0x00, 0x65, 0x28, 0x78, 0x29, 0x61, 0x6d, 0x69, 0x6e, 0x65, 0x20, 0x6c,
        0x6f, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x28, 0x73, 0x29, 0x65, 0x61, 0x72, 0x63, 0x68,
        0x00, 0x28, 0x42, 0x29, 0x61, 0x73, 0x68, 0x00, 0x28, 0x3e, 0x29, 0x20, 0x67, 0x6f, 0x20, 0x64,
        0x6f, 0x77, 0x6e, 0x73, 0x74, 0x61, 0x69, 0x72, 0x73, 0x00, 0x28, 0x3c, 0x29, 0x20, 0x67, 0x6f,
        0x20, 0x75, 0x70, 0x73, 0x74, 0x61, 0x69, 0x72, 0x73, 0x00, 0x28, 0x48, 0x29, 0x6f, 0x6c, 0x64,
        0x20, 0x70, 0x61, 0x72, 0x6c, 0x65, 0x79, 0x00, 0x28, 0x44, 0x29, 0x69, 0x73, 0x61, 0x72, 0x6d,
        0x20, 0x74, 0x72, 0x61, 0x70, 0x00, 0x28, 0x6b, 0x29, 0x69, 0x63, 0x6b, 0x00, 0x28, 0x6a, 0x29,
        0x75, 0x6d, 0x70, 0x00, 0x28, 0x6e, 0x29, 0x61, 0x6d, 0x65, 0x20, 0x4d, 0x6f, 0x6e, 0x73, 0x74,
        0x65, 0x72, 0x20, 0x6f, 0x72, 0x20, 0x49, 0x74, 0x65, 0x6d, 0x00, 0x28, 0x43, 0x29, 0x6f, 0x6d,
        0x6d, 0x75, 0x6e, 0x65, 0x20, 0x77, 0x69, 0x74, 0x68, 0x20, 0x47, 0x6f, 0x64, 0x73, 0x00, 0x28,
        0x57, 0x29, 0x65, 0x69, 0x67, 0x68, 0x74, 0x20, 0x63, 0x68, 0x65, 0x63, 0x6b, 0x00, 0x28, 0x53,
        0x29, 0x74, 0x61, 0x74, 0x75, 0x73, 0x20, 0x53, 0x63, 0x72, 0x65, 0x65, 0x6e, 0x00, 0x4d, 0x41,
        0x4a, 0x49, 0x4b, 0x20, 0x43, 0x6f, 0x6d, 0x6d, 0x61, 0x6e, 0x64, 0x20, 0x53, 0x75, 0x6d, 0x6d,
        0x61, 0x72, 0x79, 0x00, 0x79, 0x6f, 0x75, 0x72, 0x20, 0x73, 0x70, 0x65, 0x65, 0x64, 0x20, 0x69,
        0x73, 0x20, 0x6f, 0x76, 0x65, 0x72, 0x20, 0x32, 0x37, 0x21, 0x21, 0x00, 0x64, 0x69, 0x65, 0x20,
        0x6f, 0x72, 0x20, 0x77, 0x61, 0x69, 0x74, 0x20, 0x6f, 0x75, 0x74, 0x20, 0x69, 0x6e, 0x66, 0x69,
        0x6e, 0x69, 0x74, 0x79, 0x3f, 0x2e, 0x2e, 0x2e, 0x64, 0x69, 0x65, 0x3f, 0x20, 0x28, 0x79, 0x2f,
        0x6e, 0x29, 0x00, 0x52, 0x65, 0x61, 0x6c, 0x6c, 0x79, 0x20, 0x51, 0x75, 0x69, 0x74, 0x3f, 0x28,
        0x79, 0x2f, 0x6e, 0x29, 0x00, 0x72, 0x75, 0x6e, 0x00, 0x74, 0x68, 0x65, 0x73, 0x65, 0x20, 0x73,
        0x74, 0x61, 0x69, 0x72, 0x73, 0x20, 0x61, 0x72, 0x65, 0x20, 0x62, 0x72, 0x6f, 0x6b, 0x65, 0x6e,
        0x21, 0x00, 0x3f, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x68, 0x65, 0x6c, 0x70, 0x00, 0x67, 0x65, 0x31,
        0x00, 0x79, 0x6f, 0x75, 0x20, 0x61, 0x72, 0x65, 0x20, 0x6e, 0x6f, 0x20, 0x6c, 0x6f, 0x6e, 0x67,
        0x65, 0x72, 0x20, 0x61, 0x73, 0x20,
    },
};
/* ===== End inlined source: INITTEXT.C ===== */

/* ===== Begin inlined source: phasetur.c ===== */
#include "qapi.h"
#include "actors.h"
#include "gstate.h"
/* Phase turn loop recovered from MAJIK.EXE (MAJIK+0x4747). */

/* Effect record view: handler at +0x0a, run flags at +0x0c (bit 1 chains
   a run on, 0x80 = freed), tag at +0x0e. */
typedef qmajik_effect_record phase_record;

/* The record a creature runs in place of a turn; the event-kind word at
   +0x0c indexes the handler table at 0x4E121, as the event pump does. */
typedef qmajik_effect_record phase_action;

typedef int (far *phase_handler)();

#define phase_active_actor (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(309))
#define phase_creature_list (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(319))
#define phase_hero (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(323))
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define phase_handlers \
    ((phase_handler far *)(&master_variant_table_end + \
                           QMAJIK_MASTER_HANDLER_TABLE_OFFSET))


#define phase_monclock_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(365))

/* The phase turn loop (MAJIK+0x4747): for every creature whose turn
   clock equals the argument, rolls two d10s for hit-point and mana
   regeneration (redrawing the panel when it is the hero's), runs its
   tag-0x3fe and then tag-0x414 effects through the handler table, lets
   it act -- the input pump for the hero, the creature turn otherwise,
   or its pending action when state bit 4 is set -- and, if its clock
   still has not moved, complains ("monclock not incd") and banks its
   pace in. The walk restarts from the list head after every processed
   creature, because processing can unlink records. */
int run_phase_turns(int clock)
{
    qmajik_actor far *actor;
    phase_record far *record;
    phase_record far *next;
    int player_result;
    register int handler_result;
    register int hero_hit_points;

    player_result = 0;
    actor = phase_creature_list;
    while (actor != 0) {
        if (actor->stored_moves == clock) {
            handler_result = 0;
            phase_active_actor = actor;

        if (random_below(QMAJIK_REGENERATION_ROLL_FACES) <
            QMAJIK_REGENERATION_ROLL_UNDER) {
            actor->stats->hit_points +=
                actor->stats->base_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX] /
                    QMAJIK_REGENERATION_STAT_DIVISOR + 1;
            actor->stats->hit_points =
                actor->stats->hit_points > actor->stats->maximum_hit_points
                    ? actor->stats->maximum_hit_points
                    : actor->stats->hit_points;
            if (actor == phase_hero)
                draw_hit_points(actor);
        }

        if (random_below(QMAJIK_REGENERATION_ROLL_FACES) <
            QMAJIK_REGENERATION_ROLL_UNDER) {
            actor->stats->mana +=
                actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] /
                    QMAJIK_REGENERATION_STAT_DIVISOR + 1;
            actor->stats->mana =
                actor->stats->mana > actor->stats->maximum_mana
                    ? actor->stats->maximum_mana
                    : actor->stats->mana;
            if (actor == phase_hero)
                draw_mana(actor);
        }

        hero_hit_points = phase_hero->stats->hit_points;
        if ((record = (phase_record far *)find_record_by_tag(
                 actor->effects, QMAJIK_TAG_PRE_ACTION_PHASE)) != 0) {
            do {
                next = record;
                while ((next->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                    next = next->next;
                next = next->next;

                if (record->handler != 0 &&
                    (handler_result = phase_handlers[record->handler](
                         actor, record)) != 0)
                    break;
                if (handler_result != 0 && record->flags != QMAJIK_RECORD_FREED)
                    detach_and_free_effect(actor, record);
                record = (phase_record far *)find_record_by_tag(
                    next, QMAJIK_TAG_PRE_ACTION_PHASE);
            } while (record != 0);
        }

        if (handler_result == 0) {
            if ((record = (phase_record far *)find_record_by_tag(
                     actor->effects, QMAJIK_TAG_ACTION_PHASE)) == 0) {
                if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
                    if (actor->pending_action.record != 0)
                        handler_result =
                            phase_handlers[(int)((phase_action far *)
                                actor->pending_action.record)->flags](actor);
                    goto action_complete;
                } else {
                    if (actor != phase_hero)
                        goto run_creature_turn;
                    player_result = player_input_loop(actor);
actor_turn_complete:
                    if (phase_hero->stats->hit_points !=
                        hero_hit_points) {
                        draw_hit_points(phase_hero);
                        hero_hit_points =
                            phase_hero->stats->hit_points;
                    }
                    goto action_complete;
run_creature_turn:
                    creature_turn(actor);
                    goto actor_turn_complete;
                }
            } else {
                if ((actor->state_flags & QMAJIK_CREATURE_CASTING) == 0)
                    goto record_condition;
                if (actor->pending_action.record == 0)
                    goto record_condition;
                handler_result =
                    phase_handlers[(int)((phase_action far *)
                        actor->pending_action.record)->flags](actor);
                goto record_condition;
record_loop:
                    next = record->next;
                    if (record->handler != 0 &&
                        (handler_result = phase_handlers[record->handler](
                             actor, record)) != 0)
                        goto action_complete;
                    record = (phase_record far *)find_record_by_tag(
                        next, QMAJIK_TAG_ACTION_PHASE);
                    if (record == 0)
                        goto action_complete;
record_condition:
                if (handler_result == 0)
                    goto record_loop;
            }

action_complete:
            if (phase_hero->stats->hit_points != hero_hit_points) {
                draw_hit_points(phase_hero);
                hero_hit_points = phase_hero->stats->hit_points;
            }
        }

            if (actor != 0 && player_result == 0 &&
                (actor->state_flags & QMAJIK_CREATURE_GONE) == 0 && actor->stored_moves == clock) {
                write_message_line(phase_monclock_message);
                actor->stored_moves += pace_after_effects(actor);
            }
            actor = phase_creature_list;
        } else {
            actor = actor->next;
        }
    }
    return 0;
}
/* ===== End inlined source: phasetur.c ===== */
/* ===== Begin inlined source: dirall.c ===== */
#include "qconst.h"
/* Original direction helper translation unit recovered from MAJIK.EXE. */

/* ===== Begin inlined source: direct.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
/* Direction index from a row/column delta, recovered from MAJIK.EXE (MAJIK+0x4B4D). */

int __abs__(int operand);

/* The per-direction step tables at image 0x40580 / 0x40594. */
#define direction_columns (*(int near (*)[10])QMAJIK_GAME_DATA_ADDRESS(16))
#define direction_rows (*(int near (*)[10])QMAJIK_GAME_DATA_ADDRESS(36))

/* Returns the keypad-style direction (1..9, never 5) whose row and
   column steps match the delta's signs, or 0 when none does. The scan
   only ever accepts matching row and column indexes. */
int direction_from_delta(int row_delta, int column_delta)
{
    register int row_direction;
    register int column_direction;
    int row_sign;
    int column_sign;

    if (row_delta == 0) {
        row_sign = 0;
    } else {
        row_sign = row_delta / __abs__(row_delta);
    }
    if (column_delta == 0) {
        column_sign = 0;
    } else {
        column_sign = column_delta / __abs__(column_delta);
    }
    for (row_direction = 1; row_direction < 10; ++row_direction) {
        for (column_direction = 1; column_direction < 10; ++column_direction) {
            if (direction_rows[row_direction] == row_sign &&
                direction_columns[column_direction] == column_sign &&
                row_direction == column_direction && row_direction != 5)
                return row_direction;
        }
    }
    return 0;
}
/* ===== End inlined source: direct.c ===== */
/* ===== Begin inlined source: diraway.c ===== */
#include "qapi.h"
#include "actors.h"
#include "gstate.h"
/* Choose a walkable direction away from a target (MAJIK+0x4BE1). */


/* Picks the direction pointing from the target toward the actor (that
   is, directly away from the target). While the square one step that
   way refuses the record, rerolls up to sixteen times -- the reroll
   spins until its odd d9-doubled draw lands on five, so every retry
   yields direction 5. Answers the direction, or 0 after sixteen
   failures. */
int choose_direction_away(qmajik_actor far *actor,
                          qmajik_actor far *target)
{
    int row_delta;
    int column_delta;
    int direction;
    int attempts;

    row_delta = actor->row - target->row;
    column_delta = actor->column - target->column;
    direction = direction_from_delta(row_delta, column_delta);
    attempts = 0;
    while (cell_accepts_object(
               actor->row + shared_game_state.row_steps[direction],
               actor->column + shared_game_state.column_steps[direction]) == 0
           && attempts < QMAJIK_DIRECTION_RETRY_LIMIT) {
        while ((direction = (rand() % QMAJIK_DIRECTION_ROLL_FACES) *
                             QMAJIK_DIRECTION_ROLL_MULTIPLIER +
                             QMAJIK_DIRECTION_ROLL_BASE) !=
               QMAJIK_DIRECTION_CENTER)
            ;
        ++attempts;
    }
    if (attempts < QMAJIK_DIRECTION_RETRY_LIMIT)
        return direction;
    return 0;
}
/* ===== End inlined source: diraway.c ===== */
/* ===== End inlined source: dirall.c ===== */
/* ===== Begin inlined source: actsee.c ===== */
#include "qconst.h"
/* Original actor awareness and visibility translation unit. */

/* ===== Begin inlined source: notice.c ===== */
#include "qapi.h"
#include "actors.h"
#include "maptypes.h"
#include "gstate.h"
/* Creature noticing-the-hero check recovered from MAJIK.EXE (MAJIK+0x4C8B). */

enum actor_awareness_data_offset {
    ACTOR_AWARENESS_HERO_POINTER_OFFSET = 323,
    ACTOR_AWARENESS_MAP_POINTER_OFFSET = 264,
    ACTOR_AWARENESS_MUFFLED_TEXT_OFFSET = 383,
    ACTOR_AWARENESS_AWOKE_TEXT_OFFSET = 408,
    ACTOR_AWARENESS_TARGET_PREFIX_OFFSET = 441,
    ACTOR_AWARENESS_TARGET_SUFFIX_OFFSET = 446
};

#define ACTOR_AWARENESS_FIELD_LIST_POINTER_OFFSET 8U

enum actor_awareness_rule {
    ACTOR_AWARENESS_LEVEL_DIVISOR = 2,
    ACTOR_AWARENESS_HEARING_BASE = 10,
    ACTOR_AWARENESS_WAKE_ROLL_FACES = 40,
    ACTOR_AWARENESS_WAKE_ROLL_UNDER = 2,
    ACTOR_AWARENESS_FOOTSTEP_RANGE_SQUARED = 100,
    ACTOR_AWARENESS_CLOSE_RANGE_SQUARED = 9,
    AWARE_RECONSIDER_ROLL_FACES = 20,
    AWARE_RECONSIDER_ROLL_UNDER = 5,
    ACTOR_AWARENESS_TIMID_HERO_LIMIT = 5,
    ACTOR_AWARENESS_WARY_HERO_MINIMUM = 3,
    ACTOR_AWARENESS_TIMID_TEMPERAMENT = 0,
    AWARE_RECONSIDERS_TEMPERAMENT = 2,
    AWARE_ALWAYS_HUNTS_TEMPERAMENT_1 = 7,
    AWARE_ALWAYS_HUNTS_TEMPERAMENT_2 = 8,
    AWARE_ALWAYS_HUNTS_TEMPERAMENT_3 = 4,
    AWARE_ALWAYS_HUNTS_TEMPERAMENT_4 = 5,
    ACTOR_AWARENESS_WARY_TEMPERAMENT = 6
};

/* Creature record, 49 bytes (recomp/NAMING.md). The check reads the
   quarry, the level (half-plus-ten is the hearing radius), the
   state-flag bit 2 (asleep/banked), the temperament ladder byte, and
   the modes byte (bit 1 never notices, bit 0x10 treads softly). */
typedef qmajik_actor notice_actor;

struct notice_row {
    qmajik_index_cell cells[QMAJIK_MAP_COLUMNS];
};

#define notice_hero \
    (*(notice_actor far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(ACTOR_AWARENESS_HERO_POINTER_OFFSET))
#define notice_map \
    (*(struct notice_row far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(ACTOR_AWARENESS_MAP_POINTER_OFFSET))
extern unsigned char floor_list_table;
/* The record-list table at image 0x40AD2, one far pointer a slot. */
#define notice_field_groups \
    (*(void far * far * far *) \
         (&floor_list_table + ACTOR_AWARENESS_FIELD_LIST_POINTER_OFFSET))
extern char far shared_message_buffer[];
#define notice_message shared_message_buffer


#define notice_muffled_message \
    ((char near *) \
         QMAJIK_GAME_DATA_ADDRESS(ACTOR_AWARENESS_MUFFLED_TEXT_OFFSET))
#define notice_awoke_message \
    ((char near *) \
         QMAJIK_GAME_DATA_ADDRESS(ACTOR_AWARENESS_AWOKE_TEXT_OFFSET))
#define notice_target_prefix \
    ((char near *) \
         QMAJIK_GAME_DATA_ADDRESS(ACTOR_AWARENESS_TARGET_PREFIX_OFFSET))
#define notice_target_suffix \
    ((char near *) \
         QMAJIK_GAME_DATA_ADDRESS(ACTOR_AWARENESS_TARGET_SUFFIX_OFFSET))

/* Does this creature notice the hero (MAJIK+0x4C8B)? The hero must be
   inside the creature's hearing radius (level/2 + 10). A sleeping
   creature can be woken by footsteps -- a 2-in-40 roll within ten
   squares, or automatically within three -- unless a muffling record
   (kind 0x98) lies on either square or the hero treads softly. An awake
   one climbs the temperament ladder (7/8/4/5 always hunt; 0 timid hunts
   only past hero rank 5; 6 wary only under hero rank 3; 2 and 5 give up
   on a d20 under 5) and then fixes on the hero if it can see it,
   printing "the <name> sees you." when the hero can see it back. */
int update_actor_awareness(notice_actor far *actor)
{
    int column_difference;
    int hero_row;
    int hero_column;
    int hearing_radius;
    notice_actor far *spotted_hero;
    register int distance_squared;
    register int row_difference;

    if ((actor->modes & QMAJIK_CREATURE_NEVER_NOTICES) != 0)
        return 0;

    hearing_radius =
        actor->level / ACTOR_AWARENESS_LEVEL_DIVISOR +
        ACTOR_AWARENESS_HEARING_BASE;
    row_difference = notice_hero->row - actor->row;
    column_difference = notice_hero->column - actor->column;
    distance_squared = row_difference * row_difference +
               column_difference * column_difference;
    if (hearing_radius * hearing_radius <= distance_squared)
        return 0;

    if (random_below(ACTOR_AWARENESS_WAKE_ROLL_FACES) <
            ACTOR_AWARENESS_WAKE_ROLL_UNDER &&
        distance_squared <= ACTOR_AWARENESS_FOOTSTEP_RANGE_SQUARED &&
        (actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
        if (find_record_by_kind(
                notice_field_groups[
                    notice_map[notice_hero->row]
                        .cells[notice_hero->column]
                        .record_list],
                QMAJIK_EFFECT_SILENCING_FIELD) == 0 &&
            (notice_hero->modes & QMAJIK_CREATURE_FLYING) == 0)
            set_record_state(actor, QMAJIK_CREATURE_HUNTING);
    }

    if (actor->quarry != 0 && (actor->quarry->state_flags & QMAJIK_CREATURE_GONE) == 0)
        set_record_state(actor, QMAJIK_CREATURE_HUNTING);

    if (distance_squared <= ACTOR_AWARENESS_CLOSE_RANGE_SQUARED &&
        (actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
        if (find_record_by_kind(
                notice_field_groups[
                    notice_map[notice_hero->row]
                        .cells[notice_hero->column]
                        .record_list],
                QMAJIK_EFFECT_SILENCING_FIELD) != 0 ||
            find_record_by_kind(
                notice_field_groups[
                    notice_map[actor->row]
                        .cells[actor->column]
                        .record_list],
                QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
            if (find_visible_actor(
                    notice_hero->row,
                    notice_hero->column,
                    actor->row, actor->column) != 0)
                write_message_line(notice_muffled_message);
            return 0;
        } else if (find_visible_actor(
                       actor->row, actor->column,
                       notice_hero->row,
                       notice_hero->column) != 0 &&
                   (notice_hero->modes & QMAJIK_CREATURE_FLYING) == 0) {
            write_message_line(notice_awoke_message);
            set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        }
    }

    if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0)
        return 0;

    if (actor->temperament !=
            AWARE_ALWAYS_HUNTS_TEMPERAMENT_1 &&
        actor->temperament !=
            AWARE_ALWAYS_HUNTS_TEMPERAMENT_2 &&
        actor->temperament !=
            AWARE_ALWAYS_HUNTS_TEMPERAMENT_3 &&
        actor->temperament !=
            AWARE_ALWAYS_HUNTS_TEMPERAMENT_4) {
        if ((actor->temperament != ACTOR_AWARENESS_TIMID_TEMPERAMENT ||
             notice_hero->temperament <=
                 ACTOR_AWARENESS_TIMID_HERO_LIMIT) &&
            (actor->temperament != ACTOR_AWARENESS_WARY_TEMPERAMENT ||
             notice_hero->temperament >=
                 ACTOR_AWARENESS_WARY_HERO_MINIMUM)) {
            if (actor->temperament ==
                    AWARE_RECONSIDERS_TEMPERAMENT ||
                actor->temperament ==
                    AWARE_ALWAYS_HUNTS_TEMPERAMENT_4) {
                if (random_below(AWARE_RECONSIDER_ROLL_FACES) <
                    AWARE_RECONSIDER_ROLL_UNDER)
                    return 0;
            } else {
                return 0;
            }
        }
    }

    hero_row = notice_hero->row;
    hero_column = notice_hero->column;
    if ((spotted_hero = (notice_actor far *)find_visible_actor(
             actor->row, actor->column,
             hero_row, hero_column)) != 0) {
        actor->quarry = spotted_hero;

        if (find_visible_actor(
                notice_hero->row,
                notice_hero->column,
                actor->row, actor->column) != 0) {
            strcpy(notice_message, notice_target_prefix);
            strcat(notice_message, describe_related_owner(actor));
            strcat(notice_message, notice_target_suffix);
            write_message_line(notice_message);
        }
        return 1;
    }
    return 0;
}
/* ===== End inlined source: notice.c ===== */
/* ===== Begin inlined source: actorsee.c ===== */
#include "qapi.h"
#include "actors.h"
#include "maptypes.h"
#include "gstate.h"
/* Creature-to-creature line-of-sight check recovered from MAJIK.EXE (CREATURE_IN_VIEW, MAJIK+0x5071). */


#define sight_grid \
    (*(qmajik_index_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GRID_POINTER_OFFSET))
typedef qmajik_actor far * far *sight_actor_table;
extern unsigned char floor_list_table;
/* The creature-list table at image 0x40ACE, one far pointer a slot. */
#define sight_actor_lists \
    (*(sight_actor_table *)(&floor_list_table + 4U))

/* CREATURE_IN_VIEW (MAJIK+0x5071): can the creature standing at
   (start_row, start_column) see the one at (target_row, target_column)?
   Both squares must lie within twelve of each other, every square walked
   along the line must transmit sight (unless the viewer sees through
   walls), and the noticing roll at the target must beat 100 minus the
   viewer's concealment score. Hidden targets (0x20) need a viewer that
   sees the unseeable (0x40). Returns the seen creature, or null. */
qmajik_actor far *find_visible_actor(int start_row, int start_column,
                                     int target_row, int target_column)
{
    int delta_row;
    int delta_column;
    int residual_row;
    int residual_column;
    int row_step;
    int column_step;
    int line_constant;
    int line_shape;   /* 1 diagonal, 2 one row, 4 one column, 8 column-major, 0x10 row-major */
    int ignores_obstacles;
    int threshold;
    qmajik_actor far *target_actor;
    qmajik_actor far *source_actor;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    source_actor =
        sight_actor_lists[sight_grid[row][column].creature];
    if (source_actor == 0 ||
        __abs__(target_row - row) > QMAJIK_SIGHT_MAXIMUM_AXIS_DISTANCE ||
        __abs__(target_column - column) >
            QMAJIK_SIGHT_MAXIMUM_AXIS_DISTANCE ||
        (source_actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0)
        return 0;

    if ((source_actor->state_flags &
         QMAJIK_CREATURE_SEES_THROUGH_WALLS) != 0)
        ignores_obstacles = 1;
    else
        ignores_obstacles = 0;
    threshold = effective_seeing(source_actor);
    threshold = QMAJIK_PERCENT_SCALE - threshold;
    delta_row = target_row - row;
    delta_column = target_column - column;
    residual_row = __abs__(delta_row);
    residual_column = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = delta_column * row * -1 + delta_row * column;

    if (residual_row == residual_column)
        line_shape = QMAJIK_LINE_DIAGONAL;
    if (residual_column > residual_row)
        line_shape = QMAJIK_LINE_COLUMN_MAJOR;
    if (residual_row > residual_column)
        line_shape = QMAJIK_LINE_ROW_MAJOR;
    if (residual_row == 0)
        line_shape = QMAJIK_LINE_VERTICAL;
    if (residual_column == 0)
        line_shape = QMAJIK_LINE_HORIZONTAL;

    residual_row = delta_row;
    residual_column = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (line_shape) {
        case QMAJIK_LINE_DIAGONAL:
            row += row_step;
        case QMAJIK_LINE_VERTICAL:
            column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            column += column_step;
            row = (line_constant - residual_row * column) /
                  (residual_column * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
            row += row_step;
            column = (residual_column * row + line_constant) /
                     residual_row;
            break;
        }

        if (ignores_obstacles == 0 &&
            cell_transmits_sight(row, column) == 0) {
            if (row != target_row || column != target_column)
                return 0;
        }
        delta_row = target_row - row;
        delta_column = target_column - column;
    }

    if (row != target_row || column != target_column)
        return 0;
    target_actor =
        sight_actor_lists[sight_grid[row][column].creature];
    if (target_actor == 0 || noticing_roll(row, column) < threshold)
        return 0;
    if ((target_actor->state_flags & QMAJIK_CREATURE_HIDDEN) != 0) {
        if ((source_actor->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) == 0)
            goto actor_not_visible;
    }
    return target_actor;

actor_not_visible:
    return 0;
}
/* ===== End inlined source: actorsee.c ===== */
/* ===== Begin inlined source: pathchk.c ===== */
#include "qapi.h"
#include "maptypes.h"
#include "records.h"
#include "actors.h"
#include "gstate.h"
/* Obstacle-aware line-of-sight walk recovered from MAJIK.EXE (CAN_SEE, MAJIK+0x52F8). */


/* Creature record, 49 bytes (recomp/NAMING.md). The walk reads the
   state-flag bit 8 (sees through walls) and the modes bit 0x80 (cannot
   see). */
typedef qmajik_actor path_actor;

/* Floor record view: the chain of records hanging beneath it at +0x14
   is what the walk searches for sight-blocking effects. */
typedef qmajik_pool_record path_node;

#define path_grid \
    (*(qmajik_index_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GRID_POINTER_OFFSET))
typedef path_node far * far *path_floor_table;
typedef void far * far *path_record_table;
extern unsigned char floor_list_table;
/* The floor-list table at image 0x40ACA, one far pointer a slot. */
#define path_object_lists \
    (*(path_floor_table *)&floor_list_table)
/* The record-list table at image 0x40AD2. */
#define path_field_lists \
    (*(path_record_table *)(&floor_list_table + 8U))

/* CAN_SEE (MAJIK+0x52F8): can the creature see the coordinate? The
   target must lie within twelve squares and pass the noticing roll
   against 100 minus the creature's concealment score, and every square
   walked along the line must be free of sight-stopping records (kind
   0x45c, unless a see-through record 0x55 lies with it) and of blocking
   terrain (3 doorway, 8 wall) -- all waived when the creature sees
   through walls, except plain walls. */
int can_see_coordinate(path_actor far *actor,
                            int target_row, int target_column)
{
    int terrain_kind;
    int ignores_obstacles;
    int threshold;
    int remaining_row;
    int remaining_column;
    int row_delta;
    int column_delta;
    int row_step;
    int column_step;
    int line_constant;
    int line_shape;
    void far *square_records;
    path_node far *floor_record;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (position_in_bounds(row, column) == 0 ||
        __abs__(target_row - row) > QMAJIK_ACTOR_SIGHT_RADIUS ||
        __abs__(target_column - column) > QMAJIK_ACTOR_SIGHT_RADIUS ||
        (actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0)
        return 0;

    threshold = effective_seeing(actor);
    threshold = QMAJIK_PERCENT_ROLL_FACES - threshold;
    if (noticing_roll(target_row, target_column) < threshold)
        return 0;
    if ((actor->state_flags & QMAJIK_CREATURE_SEES_THROUGH_WALLS) != 0)
        ignores_obstacles = 1;
    else
        ignores_obstacles = 0;

    remaining_row = target_row - row;
    remaining_column = target_column - column;
    row_delta = __abs__(remaining_row);
    column_delta = __abs__(remaining_column);
    row_step = remaining_row > 0 ? 1 : -1;
    column_step = remaining_column > 0 ? 1 : -1;
    line_constant = remaining_column * row * -1 +
                    remaining_row * column;

    if (row_delta == column_delta)
        line_shape = QMAJIK_LINE_SHAPE_DIAGONAL;
    if (column_delta > row_delta)
        line_shape = QMAJIK_LINE_SHAPE_COLUMN_MAJOR;
    if (row_delta > column_delta)
        line_shape = QMAJIK_LINE_SHAPE_ROW_MAJOR;
    if (row_delta == 0)
        line_shape = QMAJIK_LINE_SHAPE_SINGLE_ROW;
    if (column_delta == 0)
        line_shape = QMAJIK_LINE_SHAPE_SINGLE_COLUMN;

    row_delta = remaining_row;
    column_delta = remaining_column;
    while (remaining_row != 0 || remaining_column != 0) {
        switch (line_shape) {
        case QMAJIK_LINE_SHAPE_DIAGONAL:
            row += row_step;
        case QMAJIK_LINE_SHAPE_SINGLE_ROW:
            column += column_step;
            break;
        case QMAJIK_LINE_SHAPE_SINGLE_COLUMN:
            row += row_step;
            break;
        case QMAJIK_LINE_SHAPE_COLUMN_MAJOR:
            column += column_step;
            row = (line_constant - row_delta * column) /
                  (column_delta * -1);
            break;
        case QMAJIK_LINE_SHAPE_ROW_MAJOR:
            row += row_step;
            column = (column_delta * row + line_constant) / row_delta;
            break;
        }

        remaining_row = target_row - row;
        remaining_column = target_column - column;

        square_records =
            path_field_lists[path_grid[row][column].record_list];
        if (find_record_by_kind(square_records, QMAJIK_EFFECT_BLOCKS_CELL) != 0 &&
            ignores_obstacles == 0)
            goto path_blocked;

        floor_record =
            path_object_lists[path_grid[row][column].floor_list];
        while (floor_record != 0) {
            if (find_record_by_kind(floor_record->contents, QMAJIK_EFFECT_BLOCKS_CELL) != 0 &&
                find_record_by_kind(
                    floor_record->contents,
                    QMAJIK_EFFECT_SEE_THROUGH_OBSTACLE) == 0 &&
                ignores_obstacles == 0)
                goto path_blocked;
            floor_record = floor_record->next;
        }

        terrain_kind = path_grid[row][column].terrain;
        if ((terrain_kind == QMAJIK_TERRAIN_WALLED &&
             ignores_obstacles == 0) ||
            terrain_kind == QMAJIK_TERRAIN_WALL)
            goto path_blocked;
        continue;

path_blocked:
        if (remaining_row != 0 || remaining_column != 0)
            return 0;
        return 1;
    }
    return 1;
}
/* ===== End inlined source: pathchk.c ===== */
/* ===== Begin inlined source: actprep.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Creature-turn entry recovered from MAJIK.EXE (MAJIK+0x55F9). */

#define initialize_actor_state(actor) \
    update_actor_awareness((struct notice_actor far *)(actor))

/* The creature turn (MAJIK+0x55F9): a banked (asleep) creature only
   re-rolls its noticing check and banks its pace as turn credit;
   anything else notices once while it still has no quarry, then takes
   its AI turn. */
int creature_turn(qmajik_actor far *actor)
{
    register int turn_result;

    if (actor->state_flags & QMAJIK_CREATURE_ASLEEP) {
        initialize_actor_state(actor);
        actor->stored_moves += pace_after_effects(actor);
        return 0;
    }

    if (actor->quarry == 0)
        initialize_actor_state(actor);
    turn_result = object_ai_turn(actor);
    return turn_result;
}
/* ===== End inlined source: actprep.c ===== */
/* ===== End inlined source: actsee.c ===== */

/* ---- terrain-grid clearing leaf ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

unsigned char terrain_leaf_data_prefix[2] = {0, 'p'};

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
#define QMAJIK_PART QMAJIK_PART_PRIMARY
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

/* ---- view, list, and event-queue modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Middle contiguous default-frame initialization-module run. */

unsigned char view_and_list_data_prefix[2] = {'e', '1'};

struct list_record;

/* ===== Begin inlined source: viewall.c ===== */
/* Original viewport, help, and player-input translation unit. */

/* ===== Begin inlined source: panclamp.c ===== */
/* coreutil.c part 1 (the view-corner clamps) in the C041D segment frame, recovered from MAJIK.EXE. */
/* Panel coordinate clamping helpers. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
#define QMAJIK_PART QMAJIK_PART_PRIMARY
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
/* ===== End inlined source: panclamp.c ===== */
#undef map_row
#undef map_cell
#undef QMAJIK_PART
/* ===== Begin inlined source: viewpan.c ===== */
#include "qapi.h"
#include "actors.h"
#include "maptypes.h"
#include "gstate.h"
/* Direction-sensitive scrolling-view adjustment recovered from MAJIK.EXE (MAJIK+0x570A). */

enum viewport_scroll_rule {
    VIEWPORT_CENTER_DIVISOR = 2,
    VIEWPORT_REDRAW_MODE = 0,
    VIEWPORT_REDRAWN = 1,
    VIEWPORT_UNCHANGED = 0
};

/* One 8-byte grid entry; only the creature-list slot is read here. */
typedef qmajik_index_cell viewport_row_cells[QMAJIK_MAP_COLUMNS];

/* Creature record view; only its square matters here. */
typedef qmajik_actor viewport_actor;

#define viewport_column_span (*(int near *)QMAJIK_GAME_DATA_ADDRESS(12))
#define viewport_row_span (*(int near *)QMAJIK_GAME_DATA_ADDRESS(14))
#define viewport_cells (*(viewport_row_cells far * near *)QMAJIK_GAME_DATA_ADDRESS(264))
#define viewport_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(276))
#define viewport_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(278))
#define previous_viewport_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(297))
#define previous_viewport_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(299))

/* Typed view of CELLDATA.C's canonical creature-list anchor. */
#define viewport_creature_lists \
    QMAJIK_CREATURE_LIST_TABLE(viewport_actor)
/* coreutil.c's clamp_panel_row caps at 34 (50 - 16 columns) and
   clamp_panel_column at 76 (100 - 24 rows): the names are swapped
   there, so the aliases straighten them. */
#define clamp_viewport_column clamp_panel_row
#define clamp_viewport_row clamp_panel_column
/* MAJIK+0x570A: after the creature at (row, column) moves with the given
   arrow-key code, scrolls the view when it stands within `margin`
   squares of the edge it is moving toward, or recentres outright when
   it left the view. Answers 1 when the view was redrawn. The style
   argument is never read. */
int adjust_scrolling_view(int row, int column, register int direction,
                          register int margin,
                          unsigned char display_style)
{
    int column_near_edge;
    int column_far_edge;
    int row_far_edge;
    int row_near_edge;
    viewport_actor far *focus_creature;

    focus_creature = viewport_creature_lists[
        viewport_cells[row][column].creature];
    if (record_is_in_view(focus_creature) == 0) {
        viewport_row =
            focus_creature->row - QMAJIK_VIEW_ROWS / VIEWPORT_CENTER_DIVISOR;
        viewport_column =
            focus_creature->column -
            QMAJIK_VIEW_COLUMNS / VIEWPORT_CENTER_DIVISOR;
        viewport_column = clamp_viewport_column(viewport_column);
        viewport_row = clamp_viewport_row(viewport_row);
        goto redraw_viewport;
    }

    column_near_edge = viewport_column + margin;
    column_far_edge = viewport_column + viewport_column_span - margin;
    row_far_edge = viewport_row + viewport_row_span - margin;
    row_near_edge = viewport_row + margin;

    if (column >= column_far_edge &&
        (direction == QMAJIK_KEY_DOWN || direction == QMAJIK_KEY_END ||
         direction == QMAJIK_KEY_PAGE_DOWN)) {
        viewport_column =
            viewport_column + viewport_column_span -
            margin * QMAJIK_SCROLL_STEP;
        viewport_column =
            QMAJIK_MAP_COLUMNS -
                        viewport_column_span / VIEWPORT_CENTER_DIVISOR <
                    viewport_column
                ? QMAJIK_MAP_COLUMNS -
                      viewport_column_span / VIEWPORT_CENTER_DIVISOR
                : viewport_column;
        if (previous_viewport_column != viewport_column)
            goto redraw_viewport;
    }
    if (column <= column_near_edge &&
        (direction == QMAJIK_KEY_UP || direction == QMAJIK_KEY_HOME ||
         direction == QMAJIK_KEY_PAGE_UP)) {
        viewport_column = margin * QMAJIK_SCROLL_STEP +
                          (viewport_column - viewport_column_span);
        viewport_column = clamp_viewport_column(viewport_column);
        if (previous_viewport_column != viewport_column)
            goto redraw_viewport;
    }
    if (row >= row_far_edge &&
        (direction == QMAJIK_KEY_PAGE_UP ||
         direction == QMAJIK_KEY_RIGHT ||
         direction == QMAJIK_KEY_PAGE_DOWN)) {
        viewport_row = viewport_row + viewport_row_span -
                       margin * QMAJIK_SCROLL_STEP;
        viewport_row =
            QMAJIK_MAP_ROWS - viewport_row_span / VIEWPORT_CENTER_DIVISOR <
                    viewport_row
                ? QMAJIK_MAP_ROWS -
                      viewport_row_span / VIEWPORT_CENTER_DIVISOR
                : viewport_row;
        if (previous_viewport_row != viewport_row)
            goto redraw_viewport;
    }
    if (row <= row_near_edge &&
        (direction == QMAJIK_KEY_LEFT || direction == QMAJIK_KEY_HOME ||
         direction == QMAJIK_KEY_END)) {
        viewport_row = margin * QMAJIK_SCROLL_STEP +
                       (viewport_row - viewport_row_span);
        viewport_row = clamp_viewport_row(viewport_row);
        if (previous_viewport_row != viewport_row) {
redraw_viewport:
            redraw_map_viewport(viewport_row, viewport_column,
                                VIEWPORT_REDRAW_MODE);
            return VIEWPORT_REDRAWN;
        }
    }
    return VIEWPORT_UNCHANGED;
}
/* ===== End inlined source: viewpan.c ===== */
#define value_record roll_value_record
#define map_cell roll_map_cell
#define map_row roll_map_row
#define map_grid roll_map_grid
#define flag_record roll_flag_record
#define pointer_flags roll_pointer_flags
/* ===== Begin inlined source: diceroll.c ===== */
/* coreutil.c part 2 (roll_dice_total) in the C041D segment frame, recovered from MAJIK.EXE. */
/* Initialization-segment dice-pool helper. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
#define QMAJIK_PART QMAJIK_PART_SECONDARY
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
/* ===== End inlined source: diceroll.c ===== */
#undef QMAJIK_PART
#undef pointer_flags
#undef flag_record
#undef map_grid
#undef map_row
#undef map_cell
#undef value_record
/* ===== Begin inlined source: contkey.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Display the continue prompt and wait for a key (MAJIK+0x5959). */

#include <stdio.h>

extern unsigned char video_class;
/* The presentation context's text colour (image 0x522DD). */
#define continue_text_color \
    (*(int far *)((unsigned char far *)&video_class + 44U))

#define continue_prompt ((char near *)QMAJIK_GAME_DATA_ADDRESS(457))

/* Flushes stdin, prints the continue prompt at the top corner, and
   blocks on getc for the RETURN; the key itself is discarded. */
int wait_for_continue_key(void)
{
    char key;

    fflush(stdin);
    moveto(1, 1);
    draw_game_text(continue_text_color, continue_prompt);
    key = getc(stdin);
    fflush(stdin);
    key = (char)key;
    return 0;
}
/* ===== End inlined source: contkey.c ===== */
/* ===== Begin inlined source: viewdraw.c ===== */
#include "qapi.h"
#include "maptypes.h"
#include "gstate.h"
/* Scrolling map viewport redraw recovered from MAJIK.EXE (REDRAW_VIEW, MAJIK+0x59E6). */

#define viewdraw_view_columns \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_COLUMNS_OFFSET))
#define viewdraw_view_rows \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_ROWS_OFFSET))
#define viewdraw_view_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_TOP_OFFSET))
#define viewdraw_view_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_LEFT_OFFSET))
#define viewdraw_shown_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SHOWN_TOP_OFFSET))
#define viewdraw_shown_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_SHOWN_LEFT_OFFSET))
#define viewdraw_glyph_text \
    (*(unsigned char near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GLYPH_ECHO_OFFSET))
#define viewdraw_wipe_words \
    (*(qmajik_far_pointer_words near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_WIPE_IMAGE_OFFSET))
#define viewdraw_terrain \
    (*(qmajik_display_grid_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))
/* Square pixel steps from the presentation context (0x522CB/0x522E3). */
#define viewdraw_step_across \
    (*(int far *)((unsigned char far *)&video_class + 26U))
#define viewdraw_step_down \
    (*(int far *)((unsigned char far *)&video_class + 50U))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

/* REDRAW_VIEW (MAJIK+0x59E6): draws the view whose top-left map square
   is (source_row_start, source_column_start), erasing with the wipe
   image and skipping squares whose glyph the last-drawn corner already
   shows -- unless force_redraw insists. Map rows run across the screen,
   columns down. */
int redraw_map_viewport(int source_row_start, int source_column_start,
                        int force_redraw)
{
    int end_column;
    int end_row;
    int source_column;
    int source_row;
    int glyph;
    register int row_offset;
    register int column_offset;

    end_column = source_column_start + viewdraw_view_columns;
    end_column = end_column > QMAJIK_LAST_MAP_COLUMN ?
                     QMAJIK_LAST_MAP_COLUMN : end_column;
    end_row = source_row_start + viewdraw_view_rows;
    end_row = end_row > QMAJIK_LAST_MAP_ROW ?
               QMAJIK_LAST_MAP_ROW : end_row;
    source_column = source_column_start;
    source_row = source_row_start;

    for (row_offset = 0; row_offset < viewdraw_view_rows;
         ++row_offset) {
        for (column_offset = 0;
             column_offset < viewdraw_view_columns;
             ++column_offset) {
            if (source_row > end_row || source_column > end_column) {
                putimage(
                    (row_offset + 1) * viewdraw_step_across,
                    (column_offset + 1) * viewdraw_step_down,
                    viewdraw_wipe_words.offset,
                    viewdraw_wipe_words.segment, 0);
            } else {
                glyph = viewdraw_terrain[source_row]
                            .cells[source_column].glyph;
                if (glyph != ' ') {
                    if (viewdraw_shown_top + row_offset > QMAJIK_LAST_MAP_ROW ||
                        viewdraw_shown_left + column_offset >
                            QMAJIK_LAST_MAP_COLUMN ||
                        viewdraw_terrain[viewdraw_shown_top + row_offset]
                                .cells[viewdraw_shown_left +
                                       column_offset]
                                .glyph != glyph ||
                        force_redraw != 0) {
                        putimage(
                            (row_offset + 1) * viewdraw_step_across,
                            (column_offset + 1) * viewdraw_step_down,
                            viewdraw_wipe_words.offset,
                            viewdraw_wipe_words.segment, 0);
                        moveto(
                            (row_offset + 1) * viewdraw_step_across,
                            (column_offset + 1) * viewdraw_step_down);
                        viewdraw_glyph_text = glyph;
                        draw_game_text(
                            0, &viewdraw_glyph_text);
                    }
                } else if (viewdraw_terrain[viewdraw_shown_top + row_offset]
                                   .cells[viewdraw_shown_left +
                                          column_offset]
                                   .glyph != ' ') {
                    putimage(
                        (row_offset + 1) * viewdraw_step_across,
                        (column_offset + 1) * viewdraw_step_down,
                        viewdraw_wipe_words.offset,
                        viewdraw_wipe_words.segment, 0);
                }
            }
            ++source_column;
        }
        source_column = source_column_start;
        ++source_row;
    }
    viewdraw_shown_top = viewdraw_view_top;
    viewdraw_shown_left = viewdraw_view_left;
    if (force_redraw != 0)
        draw_layered_viewport_border();
    return 0;
}
/* ===== End inlined source: viewdraw.c ===== */
/* ===== Begin inlined source: misview.c ===== */
#include "qapi.h"
#include "actors.h"
#include "gstate.h"

#define view_row (*(int near *)QMAJIK_GAME_DATA_ADDRESS(276))
#define view_height (*(int near *)QMAJIK_GAME_DATA_ADDRESS(14))
#define view_column (*(int near *)QMAJIK_GAME_DATA_ADDRESS(278))
#define view_width (*(int near *)QMAJIK_GAME_DATA_ADDRESS(12))

/* True when the record's square lies inside the shown view rectangle
   (image 0x5BB1; catalog WITHIN_VIEW). */
int record_is_in_view(qmajik_actor far *record)
{
    return record->row >= view_row &&
           record->row < view_row + view_height &&
           record->column >= view_column &&
           record->column < view_column + view_width;
}

/* True when a square lies inside the shown view rectangle (image
   0x5C03; catalog SQUARE_WITHIN_VIEW). */
int position_is_in_view(int row, int column)
{
    return row >= view_row &&
           row < view_row + view_height &&
           column >= view_column &&
           column < view_column + view_width;
}
/* ===== End inlined source: misview.c ===== */
/* ===== Begin inlined source: help.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Keyboard-command help screen recovered from MAJIK.EXE (MAJIK+0x5C40). */

enum help_screen_layout {
    HELP_ENTRY_COUNT = 36,
    HELP_ENTRY_COLUMN_COUNT = 2,
    HELP_TITLE_COLUMN = 20,
    HELP_LEFT_COLUMN = 6,
    HELP_RIGHT_COLUMN = 32,
    HELP_CHARACTER_HEIGHT_DIVISOR = 2,
    HELP_LINE_TOP_PADDING = 5,
    HELP_ENTRY_TOP_ROW = 2,
    HELP_CONTINUE_ROW = 21,
    HELP_REDRAW_MODE = 1,
    HELP_TITLE_DATA_OFFSET = 978,
    HELP_ENTRIES_DATA_OFFSET = 110
};

#define HELP_STEP_DOWN_DISPLAY_OFFSET 50U
#define HELP_CHAR_WIDTH_DISPLAY_OFFSET 34U
#define HELP_TEXT_COLOUR_DISPLAY_OFFSET 44U
#define HELP_CHAR_HEIGHT_DISPLAY_OFFSET 56U


/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;

/* Presentation-context metrics (recomp/NAMING-catalog.md section 12). */
#define help_step_down \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_STEP_DOWN_DISPLAY_OFFSET))
#define help_char_width \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_CHAR_WIDTH_DISPLAY_OFFSET))
#define help_text_color \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_TEXT_COLOUR_DISPLAY_OFFSET))
#define help_char_height \
    (*(int far *)((unsigned char far *)&video_class + \
                  HELP_CHAR_HEIGHT_DISPLAY_OFFSET))

#define help_view_top \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_TOP_OFFSET))
#define help_view_left \
    (*(int near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_VIEW_LEFT_OFFSET))
#define help_hero \
    (*(void far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_HERO_POINTER_OFFSET))
#define help_title \
    ((char near *)QMAJIK_GAME_DATA_ADDRESS(HELP_TITLE_DATA_OFFSET))
#define help_entries \
    (*(char far * near (*)[HELP_ENTRY_COUNT]) \
         QMAJIK_GAME_DATA_ADDRESS(HELP_ENTRIES_DATA_OFFSET))


/* Draws the two-column command summary over the play field, waits for a
   key, then rebuilds the map view and the panel. */
int help_screen(void)
{
    register int index;

    initialize_alternate_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    moveto(help_char_width * HELP_TITLE_COLUMN, help_step_down);
    draw_game_text(help_text_color, help_title);
    for (index = 0;
         index < HELP_ENTRY_COUNT;
         index += HELP_ENTRY_COLUMN_COUNT) {
        moveto(help_char_width * HELP_LEFT_COLUMN,
               help_char_height * index / HELP_ENTRY_COLUMN_COUNT +
                   (help_char_height / HELP_CHARACTER_HEIGHT_DIVISOR +
                    HELP_LINE_TOP_PADDING) * HELP_ENTRY_TOP_ROW);
        draw_game_text(help_text_color, help_entries[index]);
        moveto(help_char_width * HELP_RIGHT_COLUMN,
               help_char_height * index / HELP_ENTRY_COLUMN_COUNT +
                   (help_char_height / HELP_CHARACTER_HEIGHT_DIVISOR +
                    HELP_LINE_TOP_PADDING) * HELP_ENTRY_TOP_ROW);
        draw_game_text(help_text_color, help_entries[index + 1]);
    }
    moveto(help_char_width * HELP_TITLE_COLUMN,
           (help_char_height / HELP_CHARACTER_HEIGHT_DIVISOR +
            HELP_LINE_TOP_PADDING) * HELP_CONTINUE_ROW);
    read_and_echo_key();
    initialize_graphics_text_layout();
    cleardevice();
    draw_layered_viewport_border();
    redraw_map_viewport(help_view_top, help_view_left, HELP_REDRAW_MODE);
    refresh_creature_panel(help_hero);
    draw_dungeon_level_heading();
    return 0;
}
/* ===== End inlined source: help.c ===== */
/* ===== Begin inlined source: dirhelp.c ===== */
#include "qapi.h"
/*
 * Scrambled-step helper recovered from MAJIK.EXE (MAJIK+0x5dc8).
 */



/* When the hero's movement is scrambled (inploop.c finds a kind-0x89
   effect on its chain), a directed step becomes a step in a random
   non-centre direction; answers 1 when it took over the step. */
int prepare_direction(char far *actor, int scrambled)
{
    register int direction;

    direction = scrambled;
    if (direction == 0)
        return 0;
    while ((direction = random_below(9)) == 5)
        ;
    object_attempt_step(actor, direction);
    return 1;
}
/* ===== End inlined source: dirhelp.c ===== */
/* ===== Begin inlined source: inploop.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x05E06 (0C2D:1C36).
 *
 * Runs the player's keyboard-driven action loop and dispatches the original
 * sparse command table without assembly escape hatches.
 */

enum input_actor_layout {
    INPUT_ACTOR_EFFECTS_OFFSET = 8,
    INPUT_ACTOR_ROW_OFFSET = 43,
    INPUT_ACTOR_COLUMN_OFFSET = 44,
    INPUT_ACTOR_GLYPH_OFFSET = 46
};

enum input_key_code {
    INPUT_KEY_CTRL_T = 20,
    INPUT_KEY_ESCAPE = 27,
    INPUT_KEY_HOME = 327,
    INPUT_KEY_UP = 328,
    INPUT_KEY_PAGE_UP = 329,
    INPUT_KEY_LEFT = 331,
    INPUT_KEY_RIGHT = 333,
    INPUT_KEY_END = 335,
    INPUT_KEY_DOWN = 336,
    INPUT_KEY_PAGE_DOWN = 337,
    INPUT_KEY_INSERT = 338,
    INPUT_KEY_DELETE = 339
};

enum input_rule {
    INPUT_OVERSPEED_WARNING_ROLL = 20,
    INPUT_OVERSPEED_WARNING_LIMIT = 8,
    INPUT_OVERSPEED_PACE = 27,
    INPUT_VIEW_ROW_PAN = 10,
    INPUT_VIEW_COLUMN_PAN = 5,
    INPUT_VIEW_HERO_ROW_OFFSET = 12,
    INPUT_VIEW_HERO_COLUMN_OFFSET = 8,
    INPUT_BIOS_KEY_READY = 1,
    INPUT_RUN_DIRECTION_EFFECT = 26,
    INPUT_RUN_DIRECTION_HANDLER = 105
};

enum input_game_data_offset {
    INPUT_GLYPH_TEXT_OFFSET = 96,
    INPUT_WIPE_POINTER_OFFSET = 272,
    INPUT_WIPE_SEGMENT_OFFSET = 274,
    INPUT_VIEW_TOP_OFFSET = 276,
    INPUT_VIEW_LEFT_OFFSET = 278,
    INPUT_SCROLL_MARGIN_OFFSET = 284,
    INPUT_MAP_CELLS_OFFSET = 315,
    INPUT_OVERSPEED_MESSAGE_OFFSET = 1000,
    INPUT_DIE_OR_WAIT_QUESTION_OFFSET = 1024,
    INPUT_QUIT_QUESTION_OFFSET = 1063,
    INPUT_RUN_PROMPT_OFFSET = 1081,
    INPUT_BROKEN_STAIRS_MESSAGE_OFFSET = 1085,
    INPUT_HELP_HINT_MESSAGE_OFFSET = 1110
};

/* These pointer offsets retain their original unsigned type because Turbo C
   uses 16-bit int arithmetic. */
#define INPUT_STEP_ACROSS_OFFSET 26U
#define INPUT_STEP_DOWN_OFFSET 50U
#define INPUT_FIRST_CURSOR_DELAY_BACK_OFFSET 2401U
#define INPUT_SECOND_CURSOR_DELAY_BACK_OFFSET 2399U

/* Square pixel steps from the presentation context (0x522CB/0x522E3). */
#define input_step_across \
    (*(int far *)((unsigned char far *)&video_class + INPUT_STEP_ACROSS_OFFSET))
#define input_step_down \
    (*(int far *)((unsigned char far *)&video_class + INPUT_STEP_DOWN_OFFSET))
/* Cursor-blink spin counts in the display setup block (0x51950/0x51952). */
#define first_cursor_delay \
    (*(int far *)((unsigned char far *)&video_class - INPUT_FIRST_CURSOR_DELAY_BACK_OFFSET))
#define second_cursor_delay \
    (*(int far *)((unsigned char far *)&video_class - INPUT_SECOND_CURSOR_DELAY_BACK_OFFSET))

/* Linker anchor for the byte-addressed display-runtime block. */
extern unsigned char video_class;
/* actor_is_animating really asks whether the hero is on screen. */
#define actor_is_animating(actor)                                      \
    record_is_in_view((qmajik_actor far *)(actor))
#define animate_targeting adjust_scrolling_view
/* coreutil.c's clamp_panel_column caps a view row at 76 and
   clamp_panel_row a view column at 34 (the names there are swapped). */
#define clamp_view_x clamp_panel_column
#define clamp_view_y clamp_panel_row
#define redraw_view redraw_map_viewport


#define input_wipe_offset (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_WIPE_POINTER_OFFSET))
#define input_wipe_segment (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_WIPE_SEGMENT_OFFSET))
#define input_view_top (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_VIEW_TOP_OFFSET))
#define input_view_left (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_VIEW_LEFT_OFFSET))
#define input_scroll_margin (*(int near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_SCROLL_MARGIN_OFFSET))
#define map_cells (*(char far * near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_MAP_CELLS_OFFSET))
#define input_glyph_char (*(char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_GLYPH_TEXT_OFFSET))
#define quit_question ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_QUIT_QUESTION_OFFSET))
#define broken_stairs_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_BROKEN_STAIRS_MESSAGE_OFFSET))
#define run_prompt ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_RUN_PROMPT_OFFSET))
#define overspeed_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_OVERSPEED_MESSAGE_OFFSET))
#define die_or_wait_question ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_DIE_OR_WAIT_QUESTION_OFFSET))
#define help_hint_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(INPUT_HELP_HINT_MESSAGE_OFFSET))

/* The player's turn (MAJIK+0x5E06): warns and offers death past speed
   27, blinks the hero's cursor between keys, then dispatches one
   command. Arrow keys step (keypad directions; scrambled to a random
   step by a kind-0x89 effect on the hero's chain); digits pan the view;
   Ins recentres on the hero; Del and '.' rest; 'r' starts a directed
   run (a kind-0x1a, tag-0x414 effect). Loops until a command spends the
   turn. */
int player_input_loop(char far *actor)
{
    long run_effect;
    int key;
    int run_direction;
    int movement_scrambled;
    int pace_or_response;
    register int turn_spent;
    register int acted;

    movement_scrambled = 0;
    acted = 0;
    if (random_below(INPUT_OVERSPEED_WARNING_ROLL) <
            INPUT_OVERSPEED_WARNING_LIMIT &&
        (pace_or_response = pace_after_effects(actor)) >
            INPUT_OVERSPEED_PACE) {
        pace_or_response = 0;
        while (pace_or_response != 'y' && pace_or_response != 'n') {
            write_message_line(overspeed_message);
            write_message_line(die_or_wait_question);
            pace_or_response = read_key_code();
        }
        if (pace_or_response == 'y')
            draw_six_line_panel();
    }

    draw_time();
    /* A kind-0x89 effect on the hero's own chain (+0x08) scrambles
       every directed step. */
    if (find_record_by_kind(
            *(long far *)((char far *)actor + INPUT_ACTOR_EFFECTS_OFFSET),
            QMAJIK_EFFECT_CONFUSION) != 0)
        movement_scrambled = 1;
    if (actor_is_animating(actor) == 0)
        animate_targeting(QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET),
                          QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET), 0,
                          input_scroll_margin,
                          QMAJIK_BYTE_AT(actor, INPUT_ACTOR_GLYPH_OFFSET));
    refresh_actor_view_edges(actor);
    moveto(
        (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) - input_view_top + 1) *
            input_step_across,
        (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) - input_view_left + 1) *
            input_step_down);

    do {
        turn_spent = 0;
        if (actor_is_animating(actor) != 0) {
            /* Blink the hero while no key is waiting: wipe the square,
               spin, redraw its glyph, spin again. */
            while (bioskey(INPUT_BIOS_KEY_READY) == 0) {
                moveto(
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                         input_view_top + 1) * input_step_across,
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                         input_view_left + 1) * input_step_down);
                putimage(
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                         input_view_top + 1) * input_step_across,
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                         input_view_left + 1) * input_step_down,
                    input_wipe_offset, input_wipe_segment, 0);
                for (pace_or_response = 0; pace_or_response < first_cursor_delay; ++pace_or_response)
                    ;
                moveto(
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                         input_view_top + 1) * input_step_across,
                    (QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                         input_view_left + 1) * input_step_down);
                if ((input_glyph_char = *(char far *)(
                         map_cells +
                         (unsigned)QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) *
                             QMAJIK_TERRAIN_ROW_BYTES +
                         (unsigned)QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) *
                             QMAJIK_TERRAIN_CELL_BYTES)) != ' ')
                    draw_game_text(0, &input_glyph_char);
                for (pace_or_response = 0; pace_or_response < second_cursor_delay; ++pace_or_response)
                    ;
            }
        }

        key = read_key_code();
        switch (key) {
        case 'Q':
            clear_message_area();
            while (key != 'y' && key != 'n') {
                write_message_line(quit_question);
                key = read_key_code();
            }
            if (key == 'y')
                draw_six_line_panel();
            turn_spent = 0;
            goto command_done;
        case 'n': turn_spent = name_target(actor); goto command_done;
        case 'p': turn_spent = pick_up_item(actor); goto interacted;
        case 't': turn_spent = throw_item(actor); goto interacted;
        case 'R': turn_spent = read_scroll(actor); goto interacted;
        case 'E': turn_spent = eat_item(actor); goto interacted;
        case 'B': turn_spent = bash_direction(actor); goto interacted;
        case 'k': turn_spent = kick_direction(actor); goto interacted;
        case 'j': turn_spent = jump_actor(actor); goto interacted;
        case 'I': turn_spent = invoke_item_or_ability(actor); goto interacted;
        case 'w': turn_spent = wear_item(actor); goto interacted;
        case 'W': turn_spent = appraise_actor(actor); goto command_done;
        case 'T': turn_spent = take_off_item(actor); goto interacted;
        case 'Y': turn_spent = yell_at_tamed_monster(actor); goto command_done;
        case 'z': turn_spent = zap_held_wand(actor); goto interacted;
        case 'o': turn_spent = operate_adjacent_object(actor); goto interacted;
        case 'q': turn_spent = quaff_item(actor); goto interacted;
        case 'i': list_pack(actor); goto command_done;
        case 'P': turn_spent = stow_held_item(actor); goto command_done;
        case 'r':
            write_message_line(run_prompt);
            run_direction = choose_actor_direction(actor);
            if (run_direction == 0)
                goto command_done;
            run_effect = prepend_effect_record(
                actor, INPUT_RUN_DIRECTION_EFFECT, 0, run_direction,
                QMAJIK_TAG_ACTION_PHASE, INPUT_RUN_DIRECTION_HANDLER);
            update_actor_directed_walk(actor, run_effect);
            goto action_completed;
        case 'c': turn_spent = cast_spell(actor); goto interacted;
        case 'C': turn_spent = pray_or_sacrifice(actor); goto interacted;
        case 's': turn_spent = search_surroundings(actor); goto interacted;
        case 'x': turn_spent = examine_map_cell(actor); goto command_done;
        case 'S': show_monster_status(actor); goto command_done;
        case 'O': open_options_menu(); goto command_done;
        case 'g': turn_spent = get_item_from_pack(actor); goto interacted;
        case 'e': list_equipment(actor); goto command_done;
        case 'd': turn_spent = drop_item(actor); goto interacted;
        case 'D': turn_spent = disarm_trap(actor); goto interacted;
interacted:
            acted = 1;
            goto command_done;
        case 'H': turn_spent = parley_with_monster(actor); goto command_done;
        /* Arrow/keypad steps: Home, End, PgUp, PgDn, Left, Right, Up,
           Down onto keypad directions 7/1/9/3/4/6/8/2. */
        case INPUT_KEY_HOME: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_NORTHWEST); goto action_completed;
        case INPUT_KEY_END: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_SOUTHWEST); goto action_completed;
        case INPUT_KEY_PAGE_UP: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_NORTHEAST); goto action_completed;
        case INPUT_KEY_PAGE_DOWN: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_SOUTHEAST); goto action_completed;
        case INPUT_KEY_LEFT: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_WEST); goto action_completed;
        case INPUT_KEY_RIGHT: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_EAST); goto action_completed;
        case INPUT_KEY_UP: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_NORTH); goto action_completed;
        case INPUT_KEY_DOWN: if (prepare_direction(actor, movement_scrambled)) goto action_completed;
                    object_attempt_step(actor, QMAJIK_DIRECTION_SOUTH); goto action_completed;
        /* Digits pan the view (rows by ten, columns by five) without
           spending the turn. */
        case '7':
            input_view_top = input_view_top + -INPUT_VIEW_ROW_PAN;
            goto pan_up;
        case '1':
            input_view_top = input_view_top + -INPUT_VIEW_ROW_PAN;
            goto pan_down;
        case '9':
            input_view_top = input_view_top + INPUT_VIEW_ROW_PAN;
pan_up:
            input_view_top = clamp_view_x(input_view_top);
        case '8':
            input_view_left = input_view_left + -INPUT_VIEW_COLUMN_PAN;
            goto clamp_y;
        case '3':
            input_view_top = input_view_top + INPUT_VIEW_ROW_PAN;
pan_down:
            input_view_top = clamp_view_x(input_view_top);
        case '2':
            input_view_left = input_view_left + INPUT_VIEW_COLUMN_PAN;
            goto clamp_y;
        case '4':
            input_view_top = input_view_top + -INPUT_VIEW_ROW_PAN;
            goto clamp_x;
        case '6':
            input_view_top = input_view_top + INPUT_VIEW_ROW_PAN;
clamp_x:
            input_view_top = clamp_view_x(input_view_top);
            goto redraw;
        case '.':
            update_actor_rest(actor);
            acted = 1;
            goto action_completed;
        case '<':
            turn_spent = 0;
            write_message_line(broken_stairs_message);
            goto command_done;
        case '>':
            write_message_line(broken_stairs_message);
            turn_spent = 0;
            goto command_done;
        case INPUT_KEY_DELETE:
            update_actor_rest(actor);
action_completed:
            turn_spent = 1;
            goto command_done;
        case INPUT_KEY_INSERT:
            input_view_top = QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET) -
                INPUT_VIEW_HERO_ROW_OFFSET;
            input_view_top = clamp_view_x(input_view_top);
            input_view_left = QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET) -
                INPUT_VIEW_HERO_COLUMN_OFFSET;
clamp_y:
            input_view_left = clamp_view_y(input_view_left);
redraw:
            redraw_view(input_view_top, input_view_left, 0);
            goto command_done;
        case '?':
            help_screen();
            goto command_done;
        case INPUT_KEY_ESCAPE:
            break;
        default:
            write_message_line(help_hint_message);
            break;
        }
        goto command_done;

command_done:
        if (acted)
            refresh_creature_panel(actor);
        if (key == INPUT_KEY_HOME || key == INPUT_KEY_END ||
            key == INPUT_KEY_PAGE_UP || key == INPUT_KEY_PAGE_DOWN ||
            key == INPUT_KEY_LEFT || key == INPUT_KEY_RIGHT ||
            key == INPUT_KEY_UP || key == INPUT_KEY_DOWN ||
            key == INPUT_KEY_CTRL_T || key == '.')
            animate_targeting(QMAJIK_BYTE_AT(actor, INPUT_ACTOR_ROW_OFFSET),
                              QMAJIK_BYTE_AT(actor, INPUT_ACTOR_COLUMN_OFFSET),
                              key, input_scroll_margin,
                              QMAJIK_BYTE_AT(actor, INPUT_ACTOR_GLYPH_OFFSET));
    } while (turn_spent != 1);
    return 0;
}
/* ===== End inlined source: inploop.c ===== */
/* ===== End inlined source: viewall.c ===== */
/* ===== Begin inlined source: listhead.c ===== */
#include "qapi.h"
#include "records.h"
/* Record construction recovered from MAJIK.EXE. */

/* A prepared pool record: the fields prepare_record fills (kind,
   strength, magnitude, tag, handler -- recomp/NAMING.md). */
typedef qmajik_effect_record prepared_record;

/* The record a new one is hung from: its own effect chain at +0x08, the
   contents chain at +0x14. */
/* prepare_record: writes kind/strength/magnitude/tag/handler and clears
   both links. */

/* LINK_EFFECT (MAJIK+0x66F1): makes a record and prepends it to the
   owner's effect chain at +0x08 (a creature's own effects). */
prepared_record far *prepend_effect_record(qmajik_effect_container far *owner,
                                          int kind, int strength,
                                          int magnitude, int tag,
                                          int handler)
{
    prepared_record far *record;

    record = allocate_pool_record();
    prepare_record((int far *)record, kind, strength, magnitude,
                     tag, handler);
    record->next = owner->effects;
    if (record->next != 0)
        record->next->previous = record;
    owner->effects = record;
    return record;
}

/* MAJIK+0x6767: the same, onto the owner's contents chain at +0x14. */
prepared_record far *prepend_contents_record(qmajik_effect_container far *owner,
                                           int kind, int strength,
                                           int magnitude, int tag,
                                           int handler)
{
    prepared_record far *record;

    record = allocate_pool_record();
    prepare_record((int far *)record, kind, strength, magnitude,
                     tag, handler);
    record->next = owner->contents;
    if (record->next != 0)
        record->next->previous = record;
    owner->contents = record;
    return record;
}
/* ===== End inlined source: listhead.c ===== */
/* ===== Begin inlined source: varfind.c ===== */
#include "qapi.h"
#include "items.h"
/* Find an item in a chain by its variant byte. */

/*
 * Partial view of a pool record (see recomp/NAMING.md). The item family
 * keeps its descriptor coordinates as single bytes on top of the shared
 * header: variant at +0x0f, kind at +0x12, class at +0x13. Only the
 * chain link and the variant byte matter to this walk.
 */
/* Return the first record in the chain whose variant byte matches, or
   null when the chain runs out. No caller survives in the recovered
   source; the walk is kept because the original binary carries it. */
void far *find_item_by_variant(qmajik_item far *item, int variant)
{
    while (item != 0) {
        if (item->variant == variant)
            return item;
        item = item->next;
    }
    return 0;
}
/* ===== End inlined source: varfind.c ===== */
/* ===== Begin inlined source: listleaf.c ===== */
#include "qapi.h"
#include "records.h"
/* Record-chain searches by kind and by tag, recovered from MAJIK.EXE. */

/* Pool record view: the kind word at +0x08 is the primary key; the tag
   at +0x0e is the second identifier, searched by its own function. */
typedef qmajik_effect_record list_record;

/* FIND_BY_KIND (MAJIK+0x6818): first record in the chain whose kind
   word matches, or null. */
void far *find_record_by_kind(list_record far *record,
                                             int kind)
{
    list_record far *current;
    register int wanted;

    wanted = kind;
    current = record;
    while (current != 0) {
        if (current->kind == wanted)
            return current;
        current = current->next;
    }
    return 0;
}

/* Find-by-tag: first record in the chain whose tag matches, or null. */
void far *find_record_by_tag(list_record far *record,
                                              int tag)
{
    list_record far *current;
    register int wanted;

    wanted = tag;
    current = record;
    while (current != 0) {
        if (current->tag == wanted)
            return current;
        current = current->next;
    }
    return 0;
}
/* ===== End inlined source: listleaf.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: evcreat.c ===== */
/* eventnew.c part 1: SCHEDULE_EVENT (create_event_record), recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: eventnew.c ===== */
#include "qapi.h"
#include "events.h"
#include "gstate.h"
/* Event-record construction recovered from MAJIK.EXE (MAJIK+0x68AE/0x6979). */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define current_tick (*(int near *)QMAJIK_GAME_DATA_ADDRESS(286))

/* SCHEDULE_EVENT (MAJIK+0x68AE): builds an event due `delay` ticks from
   now and prepends it to the queue. A non-zero repeat period makes it
   recur; the callback number indexes the handler table at 0x4E121. */
int create_event_record(int repeat_period, void far *first_argument,
                        void far *second_argument,
                        void far *third_argument, int delay, int callback,
                        int integer_argument)
{
    qmajik_event_record far *record;

    record = allocate_event_record();
    record->due_tick = current_tick + delay;
    record->repeat_period = repeat_period;
    record->callback = callback;
    record->third_argument = third_argument;
    record->second_argument = second_argument;
    record->first_argument = first_argument;
    record->integer_argument = integer_argument;
    enqueue_event(record);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define event_free_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(291))
#define event_free_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(254))
#define event_exhausted_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(1121))


/* NEW_EVENT (MAJIK+0x6979): takes a record off the spare-event list, or
   carves a fresh one from the pool, and clears every field. */
qmajik_event_record far *allocate_event_record(void)
{
    qmajik_event_record far *allocated_event;
    qmajik_event_record far *record;

    if (event_free_head != 0) {
        record = event_free_head;
        event_free_head = event_free_head->next;
        allocated_event = record;
        --event_free_count;
    } else {
        if ((allocated_event = allocate_from_pool(sizeof(qmajik_event_record))) == 0)
            report_cell_group_failure(event_exhausted_message);
        record = allocated_event;
    }
    record->next = 0;
    record->previous = 0;
    record->due_tick = 0;
    record->repeat_period = 0;
    record->callback = 0;
    record->third_argument = 0;
    record->second_argument = 0;
    record->first_argument = 0;
    record->integer_argument = 0;
    return allocated_event;
}
#endif
/* ===== End inlined source: eventnew.c ===== */
/* ===== End inlined source: evcreat.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: eventadd.c ===== */
/* Event-queue prepend half of links.c, recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_PRIMARY
/* ===== Begin inlined source: links.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "events.h"
#include "gstate.h"
/* Event-queue prepend and the spare-event recycler, recovered from MAJIK.EXE. */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define link_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* ENQUEUE_EVENT (MAJIK+0x6923): prepends a record to the event queue. */
int enqueue_event(qmajik_event_record far *record)
{
    if (record != 0) {
        record->next = link_head;
        record->previous = 0;
        link_head = record;
        if (record->next != 0)
            record->next->previous = record;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define freed_event_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(291))
#define freed_event_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(254))

int free_event(qmajik_event_record far *record);

/* The event pump's unlink (MAJIK+0x6A3C): detaches an event from the
   queue and pushes it onto the spare-event list. */
int recycle_event(qmajik_event_record far * far *head,
                  qmajik_event_record far *record)
{
    if (record != 0) {
        if (record->previous != 0)
            record->previous->next = record->next;
        if (record->next != 0)
            record->next->previous = record->previous;
        if (*head == record)
            *head = record->next;
        record->next = 0;
        record->previous = 0;
        free_event(record);
    }
    return 0;
}

/* MAJIK+0x6AE0: clears the three argument pointers and prepends the
   record to the spare-event list, counting it. */
int free_event(qmajik_event_record far *record)
{
    if (record != 0) {
        record->third_argument = 0;
        record->second_argument = 0;
        record->first_argument = 0;
        record->next = freed_event_head;
        record->previous = 0;
        if (record->next != 0)
            record->next->previous = record;
        freed_event_head = record;
        ++freed_event_count;
    }
    return 0;
}
#endif

/* ===== End inlined source: links.c ===== */
/* ===== End inlined source: eventadd.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: evalloc.c ===== */
/* eventnew.c part 2: NEW_EVENT (allocate_event_record), recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: eventnew.c ===== */
#include "qapi.h"
#include "events.h"
#include "gstate.h"
/* Event-record construction recovered from MAJIK.EXE (MAJIK+0x68AE/0x6979). */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define current_tick (*(int near *)QMAJIK_GAME_DATA_ADDRESS(286))

/* SCHEDULE_EVENT (MAJIK+0x68AE): builds an event due `delay` ticks from
   now and prepends it to the queue. A non-zero repeat period makes it
   recur; the callback number indexes the handler table at 0x4E121. */
int create_event_record(int repeat_period, void far *first_argument,
                        void far *second_argument,
                        void far *third_argument, int delay, int callback,
                        int integer_argument)
{
    qmajik_event_record far *record;

    record = allocate_event_record();
    record->due_tick = current_tick + delay;
    record->repeat_period = repeat_period;
    record->callback = callback;
    record->third_argument = third_argument;
    record->second_argument = second_argument;
    record->first_argument = first_argument;
    record->integer_argument = integer_argument;
    enqueue_event(record);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define event_free_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(291))
#define event_free_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(254))
#define event_exhausted_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(1121))


/* NEW_EVENT (MAJIK+0x6979): takes a record off the spare-event list, or
   carves a fresh one from the pool, and clears every field. */
qmajik_event_record far *allocate_event_record(void)
{
    qmajik_event_record far *allocated_event;
    qmajik_event_record far *record;

    if (event_free_head != 0) {
        record = event_free_head;
        event_free_head = event_free_head->next;
        allocated_event = record;
        --event_free_count;
    } else {
        if ((allocated_event = allocate_from_pool(sizeof(qmajik_event_record))) == 0)
            report_cell_group_failure(event_exhausted_message);
        record = allocated_event;
    }
    record->next = 0;
    record->previous = 0;
    record->due_tick = 0;
    record->repeat_period = 0;
    record->callback = 0;
    record->third_argument = 0;
    record->second_argument = 0;
    record->first_argument = 0;
    record->integer_argument = 0;
    return allocated_event;
}
#endif
/* ===== End inlined source: eventnew.c ===== */
/* ===== End inlined source: evalloc.c ===== */

/* ---- event removal, chain maintenance, and dispatch modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Original wide-link, removal, and deferred-event translation unit. */

unsigned char event_chain_data_prefix[2] = {0, 0};

/* ===== Begin inlined source: eventrm.c ===== */
/* Event unlink/recycle half of links.c, recovered from MAJIK.EXE. */
#define QMAJIK_PART QMAJIK_PART_SECONDARY
/* ===== Begin inlined source: links.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "events.h"
#include "gstate.h"
/* Event-queue prepend and the spare-event recycler, recovered from MAJIK.EXE. */

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#define link_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* ENQUEUE_EVENT (MAJIK+0x6923): prepends a record to the event queue. */
int enqueue_event(qmajik_event_record far *record)
{
    if (record != 0) {
        record->next = link_head;
        record->previous = 0;
        link_head = record;
        if (record->next != 0)
            record->next->previous = record;
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define freed_event_head (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(291))
#define freed_event_count (*(int near *)QMAJIK_GAME_DATA_ADDRESS(254))

int free_event(qmajik_event_record far *record);

/* The event pump's unlink (MAJIK+0x6A3C): detaches an event from the
   queue and pushes it onto the spare-event list. */
int recycle_event(qmajik_event_record far * far *head,
                  qmajik_event_record far *record)
{
    if (record != 0) {
        if (record->previous != 0)
            record->previous->next = record->next;
        if (record->next != 0)
            record->next->previous = record->previous;
        if (*head == record)
            *head = record->next;
        record->next = 0;
        record->previous = 0;
        free_event(record);
    }
    return 0;
}

/* MAJIK+0x6AE0: clears the three argument pointers and prepends the
   record to the spare-event list, counting it. */
int free_event(qmajik_event_record far *record)
{
    if (record != 0) {
        record->third_argument = 0;
        record->second_argument = 0;
        record->first_argument = 0;
        record->next = freed_event_head;
        record->previous = 0;
        if (record->next != 0)
            record->next->previous = record;
        freed_event_head = record;
        ++freed_event_count;
    }
    return 0;
}
#endif

/* ===== End inlined source: links.c ===== */
/* ===== End inlined source: eventrm.c ===== */
#undef QMAJIK_PART
/* ===== Begin inlined source: ptrmask.c ===== */
/* coreutil.c part 3 (pointer_flag_mask) in the C041D segment frame, recovered from MAJIK.EXE. */
/* Pointer-presence mask helper. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
#define QMAJIK_PART QMAJIK_PART_TERTIARY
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
/* ===== End inlined source: ptrmask.c ===== */
#undef QMAJIK_PART
/* ===== Begin inlined source: markgrid.c ===== */
/* mapleaf.c part 2 (mark_terrain_grid) in the C041D segment frame, recovered from MAJIK.EXE. */
/* Full terrain-grid redraw marker. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_GAME_INITIALIZATION
#define QMAJIK_PART QMAJIK_PART_SECONDARY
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
/* ===== End inlined source: markgrid.c ===== */
#undef QMAJIK_PART
/* ===== Begin inlined source: remchain.c ===== */
#include "qapi.h"
#include "maptypes.h"
#include "actors.h"
#include "effects.h"
#include "gstate.h"
/* Creature effect-chain removal and expiry repair recovered from MAJIK.EXE (MAJIK+0x6BF2). */

#define removal_hero \
    (*(qmajik_actor far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(QMAJIK_HERO_POINTER_OFFSET))
#define removal_creature_list \
    (*(qmajik_actor far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(QMAJIK_CREATURE_LIST_OFFSET))
#define removal_screen_cells \
    (*(qmajik_display_row far * near *) \
         QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))
extern unsigned char master_variant_table_end;
/* The master variant table at image 0x4CA50, 33 bytes an entry. */
#define removal_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - \
          QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define REMOVAL_CLEAR_MASK(definition) \
    (*(unsigned char far *)&(definition)->clear_mask)
#define rebuild_removal_display mark_terrain_grid

enum effect_removal_storage_rule {
    QMAJIK_REMOVAL_MESSAGE_PREFIX_ADDRESS = 1125,
    QMAJIK_REMOVAL_MESSAGE_BUFFER_BYTES = 157
};

#define removal_message_prefix \
    ((char near *)QMAJIK_GAME_DATA_ADDRESS( \
         QMAJIK_REMOVAL_MESSAGE_PREFIX_ADDRESS))
extern char far shared_message_buffer[];
#define removal_message_buffer shared_message_buffer

/* Remove a run of effect records linked by QMAJIK_RECORD_RUN_CONTINUES
   from a creature's chain and recycles it. When the creature is the
   hero and a record is a timed-hero marker, its master
   variant entry says what expires: which state or mode bits to clear,
   the "you are no longer as ..." text, whether every creature must be
   redrawn and whether the whole view is rebuilt.
   Answers 1 when the creature is gone or the chain is already freed. */
int detach_and_free_effect(qmajik_actor far *actor,
                           qmajik_pool_record far *node)
{
    qmajik_pool_record far *original;
    qmajik_actor far *actor_cursor;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0 ||
        node == 0 || node->flags == QMAJIK_RECORD_FREED)
        return 1;

    original = node;
    while (node != 0) {
        if (actor == removal_hero &&
            node->kind == QMAJIK_EFFECT_TIMED_HERO_MARKER) {
            if ((removal_definitions[node->magnitude].flags &
                 QMAJIK_DEFINITION_MODIFIES_STATE) != 0)
                actor->state_flags &=
                    ~REMOVAL_CLEAR_MASK(
                        &removal_definitions[node->magnitude]);
            if ((removal_definitions[node->magnitude].flags &
                 QMAJIK_EXPIRY_CLEARS_MODES) != 0)
                actor->modes &=
                    ~REMOVAL_CLEAR_MASK(
                        &removal_definitions[node->magnitude]);
            if (removal_definitions[node->magnitude].gone_text != 0) {
                strcpy(removal_message_buffer,
                       removal_message_prefix);
                strcat(
                    removal_message_buffer,
                    removal_definitions[node->magnitude].gone_text);
                write_message_line(removal_message_buffer);
                if ((removal_definitions[node->magnitude].flags &
                     QMAJIK_DEFINITION_INVALIDATES_ACTORS) != 0) {
                    actor_cursor = removal_creature_list;
                    while (actor_cursor != 0) {
                        removal_screen_cells[actor_cursor->row]
                                            [actor_cursor->column]
                                                .flags |=
                            QMAJIK_TERRAIN_CHANGED;
                        actor_cursor = actor_cursor->next;
                    }
                }
                if (actor == removal_hero &&
                    (removal_definitions[node->magnitude].flags &
                     QMAJIK_DEFINITION_INVALIDATES_TERRAIN) != 0)
                    rebuild_removal_display();
            }
        }
        if ((node->flags & QMAJIK_RECORD_RUN_CONTINUES) == 0)
            break;
        node = node->next;
    }

    if (original->previous != 0)
        original->previous->next = node->next;
    if (node->next != 0)
        node->next->previous = original->previous;
    if (actor->effects == original)
        actor->effects = node->next;
    node->next = 0;
    original->previous = 0;
    free_record_chain(original);
    if (actor == removal_hero)
        refresh_creature_panel(actor);
    return 0;
}

#undef REMOVAL_CLEAR_MASK
#undef removal_screen_cells
#undef removal_creature_list
#undef removal_hero
/* ===== End inlined source: remchain.c ===== */
/* ===== Begin inlined source: unlrun.c ===== */
#include "qapi.h"
#include "unlinkdf.h"

/* Detach a low-bit-chained run of records from its owner's contents
   list and free the run; freed owners and freed runs are left alone. */
int detach_and_free_object_run(object_run_owner far *owner,
                               object_run_node far *node)
{
    object_run_node far *run_head;

    if (owner == 0 || owner->strength == QMAJIK_RECORD_FREED)
        return 1;

    if (node != 0) {
        if (node->flags == QMAJIK_RECORD_FREED)
            return 1;

        run_head = node;
        while (node != 0) {
            if ((node->flags & 1) == 0)
                break;
            node = node->next;
        }

        if (run_head->previous != 0)
            run_head->previous->next = node->next;
        if (node->next != 0)
            node->next->previous = run_head->previous;
        if (owner->contents == (qmajik_pool_record far *)run_head)
            owner->contents = (qmajik_pool_record far *)node->next;

        node->next = 0;
        run_head->previous = 0;
        free_object_run(run_head);
    }
    return 0;
}
/* ===== End inlined source: unlrun.c ===== */
/* ===== Begin inlined source: actchain.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Leaving-record effect dispatch recovered from MAJIK.EXE (MAJIK+0x6FBA). */

/*
 * Partial view of the shared pool-record header (recomp/NAMING.md): the
 * record a departing effect chain hangs from. Only the qualities word is
 * read here: 0x80 marks a record that has already been freed.
 */
/* Effect record view: handler number at +0x0a indexes the handler table,
   flags at +0x0c (bit 1 chains a run on, 0x80 = freed), tag at +0x0e. */
typedef qmajik_effect_record leaving_effect;

typedef void (far *action_callback)(qmajik_effect_record far *owner,
                                    leaving_effect far *record);

extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define action_callbacks \
    ((action_callback far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#define finish_action_chain(owner, chain_head)                          \
    detach_and_free_object_run((qmajik_pool_record far *)(owner),       \
                               (qmajik_effect_record far *)(chain_head))

/* Runs the tag-0x3ee (leaving) handler of every record in a departing
   chain -- the counterpart of the tag 0x3f0 an arrival runs -- then
   detaches and frees the run. Returns 1 when the owner or the chain is
   already freed, 0 otherwise. */
int run_leaving_handlers(qmajik_effect_record far *owner,
                          leaving_effect far *record)
{
    leaving_effect far *chain_head;
    register int stop;

    if (owner == 0 || owner->strength == QMAJIK_RECORD_FREED)
        goto return_one;
    if (record != 0)
        goto check_record;
    goto return_zero;

check_record:
    if (record->flags != QMAJIK_RECORD_FREED)
        goto process_records;

return_one:
    return 1;

process_records:
    stop = 0;
    chain_head = record;
    while (record != 0) {
        if ((record->flags & 1) == 0)
            stop = 1;
        if (record->tag == QMAJIK_TAG_DEPARTURE)
            action_callbacks[record->handler](owner, record);
        if (stop)
            break;
        record = record->next;
    }
    finish_action_chain(owner, chain_head);

return_zero:
    return 0;
}
/* ===== End inlined source: actchain.c ===== */
/* ===== Begin inlined source: eventdsp.c ===== */
#include "qapi.h"
#include "qconst.h"
#include "events.h"
#include "gstate.h"
/* Deferred-event dispatch recovered from MAJIK.EXE (MAJIK+0x706E). */

typedef int (far *event_callback)();

#define deferred_events (*(qmajik_event_record far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define event_callbacks \
    ((event_callback far *)(&master_variant_table_end + \
                            QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#define classify_event_callback(event)                                  \
    pointer_flag_mask((struct pointer_flags far *)(event))
#define unlink_deferred_event(head, event)                              \
    recycle_event((qmajik_event_record far * far *)(head),              \
                  (qmajik_event_record far *)(event))

#define event_missing_callback_error ((char near *)QMAJIK_GAME_DATA_ADDRESS(1147))

/* Runs every queued event whose due tick equals the clock argument
   (MAJIK+0x706E). The named argument-presence bits pick which stored
   arguments the callback
   receives. A callback returning 0 with a non-zero repeat period is
   rescheduled that many ticks out; anything else is unlinked and
   recycled. */
int dispatch_deferred_events(int clock)
{
    qmajik_event_record far *event;
    qmajik_event_record far *next;
    register int dispatch_result;

    event = deferred_events;
    while (event != 0) {
        next = event->next;
        if (event->due_tick == clock) {
            if (event->callback == 0)
                report_cell_group_failure(event_missing_callback_error);
            dispatch_result = classify_event_callback(event);
            switch (dispatch_result) {
            case 0:
                dispatch_result = event_callbacks[event->callback]();
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument);
                break;
            case QMAJIK_EVENT_HAS_SECOND_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->second_argument);
                break;
            case QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_SECOND_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->second_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_SECOND_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->second_argument, event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_SECOND_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->second_argument,
                    event->third_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_INTEGER_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->integer_argument);
                break;
            case QMAJIK_EVENT_HAS_FIRST_ARGUMENT |
                 QMAJIK_EVENT_HAS_THIRD_ARGUMENT |
                 QMAJIK_EVENT_HAS_INTEGER_ARGUMENT:
                dispatch_result = event_callbacks[event->callback](
                    event->first_argument, event->third_argument,
                    event->integer_argument);
                break;
            }
            if (dispatch_result == 0 && event->repeat_period != 0)
                event->due_tick = event->repeat_period + clock;
            else
                unlink_deferred_event(&deferred_events, event);
        }
        event = next;
    }
    return 0;
}
/* ===== End inlined source: eventdsp.c ===== */

/* ---- input and creature-walk modules ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Final contiguous default-frame initialization-module run. */

/* ===== Begin inlined source: input.c ===== */
#include "qapi.h"
#include "qconst.h"
/* Blocking key reader recovered from MAJIK.EXE (READ_KEY, MAJIK+0x072E4). */


/* Blocks on bioskey(0) and answers the ASCII code, or the scan code
   raised by the extended-key base for arrows and friends. */
unsigned read_key_code(void)
{
    unsigned key;
    unsigned ascii;
    unsigned scan;

    key = bioskey(0);
    ascii = key & QMAJIK_LOW_BYTE_MASK;
    scan = (key & QMAJIK_HIGH_BYTE_MASK) >> 8;
    return ascii == 0 ? scan + QMAJIK_EXTENDED_KEY_BASE : ascii;
}
/* ===== End inlined source: input.c ===== */
#define effect_holder walk_effect_holder
/* ===== Begin inlined source: actwalk.c ===== */
#include "qapi.h"
#include "items.h"
/* Effect-chain tag runners recovered from MAJIK.EXE (MAJIK+0x7321/0x73F3/0x74BE). */

/* Effect record view: handler at +0x0a, run flags at +0x0c (bit 1 chains
   a run on, 0x80 = freed), tag at +0x0e -- the identifier the runners
   match. */
typedef int (far *action_node_handler)(void far *context,
                                       qmajik_effect_record far *node);

extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define action_node_handlers \
    ((action_node_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

/* ANY_EFFECT_HANDLES (MAJIK+0x7321): walks an effect chain and calls the
   handler of every record carrying the wanted tag; a handler returning
   non-zero stops the walk and answers 1. Records travel in runs (flag
   bit 1 chains them); a run head marked 0x80 is skipped past. */
int any_effect_handles(qmajik_effect_record far *node, int wanted_tag,
                       void far *context)
{
    qmajik_effect_record far *next;
    qmajik_effect_record far *after_run;

    if (node == 0)
        return 0;
    while (node != 0) {
        next = node->next;
        after_run = next;
        while (after_run != 0 && (after_run->flags & 1) != 0)
            after_run = after_run->next;
        if (after_run != 0)
            after_run = after_run->next;
        if (node->tag == wanted_tag && node->handler != 0 &&
            action_node_handlers[node->handler](context, node) != 0)
            return 1;
        if (next != 0 && next->flags != QMAJIK_RECORD_FREED)
            node = next;
        else
            node = after_run;
    }
    return 0;
}

/* Item variant descriptor, 33 bytes (recomp/NAMING-catalog.md section 7).
   Only the flags word is read here: 0x8000 stops the item walk. */
/* Item kind entry, 11 bytes: the variant table hangs at +0x05. */
/* Item record view (recomp/NAMING.md): class/kind/variant name its
   descriptor; the effect chain hangs at +0x14. */
extern unsigned char item_definition_data;
/* The per-class kind tables at image 0x44C67, four bytes an entry. */
#define action_kinds \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

/* RUN_TAG_ITEMS (MAJIK+0x73F3): runs the wanted tag over an item's effect
   chain and over the items chained behind it (flag bit 1), until a freed
   record or a descriptor whose 0x8000 flag says effects stop here. */
int run_tag_items(qmajik_item far *record,
                                int wanted_tag)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *kind_entry;
    register int tag_result;
    register int stop;

    if (record == 0)
        return 0;
    tag_result = 0;
    kind_entry = action_kinds[record->item_class] + record->kind;
    descriptor = kind_entry->variants + record->variant;
    stop = tag_result;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0)
        stop = 1;
    while (record != 0) {
        tag_result = any_effect_handles(record->effects, wanted_tag, record);
        if (record->flags == QMAJIK_RECORD_FREED)
            break;
        if (stop != 0)
            break;
        if ((record->flags & 1) == 0)
            break;
        record = record->next;
    }
    return tag_result;
}

typedef qmajik_effect_owner effect_holder;

/* RUN_TAG_HOLDER (MAJIK+0x74BE): runs the wanted tag over a holder's own
   effect chain; the tag_result is discarded. */
int run_tag_holder(effect_holder far *owner, int wanted_tag)
{
    any_effect_handles((qmajik_effect_record far *)owner->effects,
                       wanted_tag, owner);
    return 0;
}
/* ===== End inlined source: actwalk.c ===== */
#undef effect_holder
