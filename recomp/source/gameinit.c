/* Whole-game storage and subsystem initialization recovered from MAJIK.EXE. */

#define QMAJIK_NATIVE_DATA_C041 1

/*
 * Initialized globals at offsets 10..35 of the original D40570 data group.
 * Keeping these fields together preserves Turbo C's original declaration
 * order: the chosen rubble glyph and the view dimensions are followed by
 * the column-direction table (the row table opens nd000a).
 */
struct gameinit_data_prefix {
    int chosen_rubble_glyph;     /* 0x4057A: 250 = 0xFA, the default rubble glyph */
    int view_width;              /* 0x4057C: columns the view shows */
    int view_height;             /* 0x4057E: rows the view shows */
    int direction_columns[10];   /* 0x40580: per-direction column steps */
};

struct gameinit_data_prefix gameinit_data_prefix = {
    250,
    16,
    24,
    {0, 1, 1, 1, 0, 0, 0, -1, -1, -1}
};

#define QMAJIK_GAMESTATE_H
#define QMAJIK_GAME_DATA_BASE \
    ((unsigned char near *)&gameinit_data_prefix - 10U)

#include "ND000A.C"
#define QMAJIK_ND000_ADDRESS(offset) ((unsigned char near *)&nd000a + (offset) - 36)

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

/* One 8-byte grid entry: three list-table indexes and the terrain word. */
struct gameinit_cell {
    unsigned floor_list;
    unsigned creature_list;
    unsigned record_list;
    int terrain;
};

typedef struct gameinit_cell gameinit_map_row[50];

/* One terrain cell: the drawn glyph and its change/seen flags. */
struct gameinit_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct gameinit_display_cell gameinit_display_row[50];

/* View of the nd002 list-table region at image 0x40AC0: the three
   tables the grid entries index (recomp/NAMING-catalog.md section 9). */
struct gameinit_pool_state {
    unsigned char nd002_head[10];    /* 0x40AC0: bytes ahead of the tables */
    void far * far *floor_lists;     /* 0x40ACA: 300 slots */
    void far * far *creature_lists;  /* 0x40ACE: 65 slots */
    void far * far *record_lists;    /* 0x40AD2: 1000 slots */
};

/* View of nd003a reaching the kind name slots at image 0x44D1A:
   forty-byte name blocks for kinds 9..0x28. */
struct gameinit_buffer_state {
    unsigned char factory_tables[0x423a];  /* item-factory data below the slots */
    void far *name_slots[40];
};

/* View reaching the presentation context's video class at 0x522B1. */
struct gameinit_option_state {
    unsigned char display_setup[0x971];    /* the display setup block */
    int video_class;                       /* 0 CGA mono, 1 EGA/VGA, 2 CGA colour */
};

extern unsigned char floor_list_table;
extern unsigned char nd003a;
extern unsigned char video_class;
#define gameinit_options                                            \
    (*(struct gameinit_option_state far *)                           \
         ((unsigned char far *)&video_class - 2417U))
#define gameinit_pools \
    (*(struct gameinit_pool_state far *) \
          ((unsigned char far *)&floor_list_table - 10U))
#define gameinit_buffers \
    (*(struct gameinit_buffer_state far *) \
          ((unsigned char far *)&nd003a - 10U))
extern int common_allocated_count;
extern int spare_record_count;
extern int record_24_allocated_count;
extern int spare_item_count;
extern int large_record_allocated_count;
extern int spare_creature_count;
extern int freed_record_count;
extern int released_item_count;
extern int released_creature_count;
extern int saved_bundle_count;
extern long spare_record_head;
extern long spare_item_head;
extern long spare_creature_head;
extern long freed_record_head;
extern long released_item_head;
extern long released_creature_head;

extern void far *allocate_game_storage(unsigned long bytes);
extern void gameinit_out_of_memory();
extern int initialize_game_buffer();
extern void initialize_graphics_runtime();
extern int initialize_terminal_state();
extern int initialize_world_tables();
extern int query_runtime_mode();
extern int apply_runtime_mode();
extern int initialize_local_runtime();
extern int initialize_terminal_resources();
extern int initialize_terminal_devices();
extern int query_option_state();
extern int apply_option_state();
extern int initialize_external_world();
extern int configure_world_mode();
extern int configure_initial_level();
extern int create_initial_world();
extern int process_world_level();
extern int update_world_level();
extern int finish_world_level();

#ifdef QMAJIK_NATIVE_DATA_C041
#define gameinit_view_columns (*(int near *)QMAJIK_ND000_ADDRESS(12))
#define gameinit_view_rows (*(int near *)QMAJIK_ND000_ADDRESS(14))
#define gameinit_map_showing (*(int near *)QMAJIK_ND000_ADDRESS(108))
#define gameinit_spare_event_count (*(int near *)QMAJIK_ND000_ADDRESS(254))
#define gameinit_grid (*(gameinit_map_row far * near *)QMAJIK_ND000_ADDRESS(264))
#define gameinit_scroll_margin (*(int near *)QMAJIK_ND000_ADDRESS(284))
#define gameinit_game_clock (*(int near *)QMAJIK_ND000_ADDRESS(286))
#define gameinit_dungeon_level (*(int near *)QMAJIK_ND000_ADDRESS(288))
#define gameinit_spare_event_offset (*(int near *)QMAJIK_ND000_ADDRESS(291))
#define gameinit_spare_event_segment (*(int near *)QMAJIK_ND000_ADDRESS(293))
#define gameinit_untraced_word (*(int near *)QMAJIK_ND000_ADDRESS(295))
#define gameinit_event_queue (*(long near *)QMAJIK_ND000_ADDRESS(305))
#define gameinit_active_actor (*(long near *)QMAJIK_ND000_ADDRESS(309))
#define gameinit_message_line (*(int near *)QMAJIK_ND000_ADDRESS(313))
#define gameinit_terrain (*(gameinit_display_row far * near *)QMAJIK_ND000_ADDRESS(315))
#define gameinit_creature_list (*(long near *)QMAJIK_ND000_ADDRESS(319))
#define gameinit_hero (*(long near *)QMAJIK_ND000_ADDRESS(323))
#else
int gameinit_view_columns;        /* 0x4057C */
int gameinit_view_rows;           /* 0x4057E */
int gameinit_map_showing;         /* 0x405DC: zero while the view is off screen */
int gameinit_spare_event_count;   /* 0x4066E */
gameinit_map_row far *gameinit_grid;      /* 0x40678: the 100x50 grid */
int gameinit_scroll_margin;       /* 0x4068C: view edge margin */
int gameinit_game_clock;          /* 0x4068E: the turn counter */
int gameinit_dungeon_level;       /* 0x40690: fixed 75 */
int gameinit_spare_event_offset;  /* 0x40693: spare-event list head, low word */
int gameinit_spare_event_segment; /* 0x40695: spare-event list head, high word */
int gameinit_untraced_word;       /* 0x40697: cleared once here; no reader recovered */
long gameinit_event_queue;        /* 0x406A1 */
long gameinit_active_actor;       /* 0x406A5 */
int gameinit_message_line;        /* 0x406A9 */
gameinit_display_row far *gameinit_terrain;  /* 0x406AB */
long gameinit_creature_list;      /* 0x406AF: live-creature list head */
long gameinit_hero;               /* 0x406B3 */
#endif

/* Program entry: allocates the grid, the terrain grid, the three list
   tables, and the kind name slots; clears every pool counter and list
   head; brings up graphics and the title; then builds level 75 and
   spins the game loop -- events due this tick, the phase turns, the
   calendar. */
void main(void)
{
    int update_result;
    register int row;
    register int column;

    /* 100 x 50 grid of 8-byte entries. */
    gameinit_grid = (gameinit_map_row far *)allocate_game_storage(40000L);
    if (gameinit_grid == 0)
        gameinit_out_of_memory();

    for (row = 0; row < 100; row++) {
        for (column = 0; column < 50; column++) {
            gameinit_grid[row][column].creature_list = 0;
            gameinit_grid[row][column].floor_list = 0;
            gameinit_grid[row][column].record_list = 0;
            gameinit_grid[row][column].terrain = 0;
        }
    }

    /* 100 x 50 terrain cells of glyph + flags. */
    gameinit_terrain =
        (gameinit_display_row far *)allocate_game_storage(10000L);
    if (gameinit_terrain == 0)
        gameinit_out_of_memory();

    for (row = 0; row < 100; row++) {
        for (column = 0; column < 50; column++) {
            gameinit_terrain[row][column].glyph = 0x20;
            gameinit_terrain[row][column].flags = 0;
        }
    }

    /* The three list tables: 300 floor, 65 creature, 1000 record slots. */
    gameinit_pools.floor_lists =
        (void far * far *)allocate_game_storage(1200L);
    if (gameinit_pools.floor_lists == 0)
        gameinit_out_of_memory();
    for (row = 0; row < 300; row++)
        gameinit_pools.floor_lists[row] = 0;

    gameinit_pools.creature_lists =
        (void far * far *)allocate_game_storage(260L);
    if (gameinit_pools.creature_lists == 0)
        gameinit_out_of_memory();
    for (row = 0; row < 65; row++)
        gameinit_pools.creature_lists[row] = 0;

    gameinit_pools.record_lists =
        (void far * far *)allocate_game_storage(4000L);
    if (gameinit_pools.record_lists == 0)
        gameinit_out_of_memory();
    for (row = 0; row < 1000; row++)
        gameinit_pools.record_lists[row] = 0;

    /* Forty-byte name blocks for item kinds 9..0x28. */
    for (row = 9; row < 40; row++) {
        gameinit_buffers.name_slots[row] = allocate_game_storage(40L);
        initialize_game_buffer(gameinit_buffers.name_slots[row], 40);
    }

    initialize_graphics_runtime(1);
    gameinit_untraced_word = 0;
    spare_record_count = 0;
    spare_item_count = 0;
    spare_creature_count = 0;
    gameinit_spare_event_count = 0;
    freed_record_count = 0;
    released_item_count = 0;
    released_creature_count = 0;
    common_allocated_count = 0;
    record_24_allocated_count = 0;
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
    gameinit_view_columns = 0x10;
    gameinit_view_rows = 0x18;
    gameinit_scroll_margin = 4;

    initialize_terminal_state();
    initialize_world_tables();
    apply_runtime_mode(query_runtime_mode(0, 0));   /* srand(time(NULL)) */
    initialize_local_runtime();
    initialize_terminal_resources();
    initialize_terminal_devices();

    gameinit_game_clock = 0;
    gameinit_message_line = 0;
    gameinit_dungeon_level = 0x4b;
    gameinit_map_showing = 0;
    /* On EGA/VGA (video class 1) in graphics modes 1 or 2, pick a blue
       background before the title. */
    if (gameinit_options.video_class == 1) {
        if (query_option_state() == 1 || query_option_state() == 2)
            apply_option_state(9);
    }
    initialize_external_world();
    apply_option_state(0);
    /* initialize_level ignores the pushed arguments. */
    configure_initial_level(gameinit_dungeon_level, 0);
    /* Schedule handler 0xb1 five thousand ticks out (the argument list
       reproduces the original push sequence; create_event_record reads
       seven parameters). */
    create_initial_world(0, 0, 0, 0, 0, 0, 0, 5000, 0xb1, 0);
    gameinit_map_showing = 1;

    for (;;) {
        process_world_level(gameinit_game_clock);
        update_result = update_world_level(gameinit_game_clock);
        gameinit_game_clock++;
        finish_world_level(gameinit_game_clock);
    }
}

/* ---- next historical module of the C041D translation unit ---- */
#undef QMAJIK_ND000_ADDRESS
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Contiguous standard-frame C041D modules. */

#define QMAJIK_NATIVE_DATA_C041 1
unsigned char c041k1_data_byte = 0x00;
#define QMAJIK_ND000_ADDRESS(offset) ((unsigned char near *)deep_dungeon_message + (offset) - 327)

#include "levelini.c"
#include "fw041d.c"
unsigned char c041k1_data_suffix = 0x6e;

/* ---- next historical module of the C041D translation unit ---- */
#undef QMAJIK_ND000_ADDRESS
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* First contiguous default-frame C041D module run. */

#define QMAJIK_NATIVE_DATA_C041 1
#include "ND000B.C"
#define QMAJIK_ND000_ADDRESS(offset) ((unsigned char near *)&nd000b + (offset) - 356)

#include "phasetur.c"
#include "dirall.c"
#include "actsee.c"

/* ---- next historical module of the C041D translation unit ---- */
#undef QMAJIK_ND000_ADDRESS
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

#define QMAJIK_NATIVE_DATA_C041 1
unsigned char mc041d_data_anchor[2] = {0x00, 0x70};
#define QMAJIK_ND000_ADDRESS(offset) ((unsigned char near *)mc041d_data_anchor + (offset) - 1146)

#define QMAJIK_SEGMENT 0x041d
#define QMAJIK_PART 1
#include "mapleaf.c"

/* ---- next historical module of the C041D translation unit ---- */
#undef QMAJIK_ND000_ADDRESS
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Middle contiguous default-frame C041D module run. */

#define QMAJIK_NATIVE_DATA_C041 1
unsigned char c041b_data_anchor[2] = {0x65, 0x31};
#define QMAJIK_ND000_ADDRESS(offset) ((unsigned char near *)c041b_data_anchor + (offset) - 1148)

struct list_record;
struct prepared_record;
struct view_record;
struct event_record;
extern void far *find_record_by_kind();
extern struct prepared_record far *prepend_effect_record();
extern struct event_record far *allocate_event_record();
extern int enqueue_event();
extern int record_is_in_view(struct view_record far *record);
extern int far draw_game_text(int mode, char far *text);
extern void far moveto();
extern void far putimage();
extern int draw_layered_viewport_border();
extern int refresh_creature_panel();
extern int object_attempt_step();
extern int redraw_map_viewport();

#define QMAJIK_CANONICAL_EVENT_DECLS 1

#include "viewall.c"
#include "listhead.c"
#include "gapfind.c"
#include "listleaf.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#define event_record creating_event_record
#include "evcreat.c"
#undef event_record
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "lnpre.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "evalloc.c"

/* ---- next historical module of the C041D translation unit ---- */
#undef QMAJIK_ND000_ADDRESS
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Original wide-link, removal, and deferred-event translation unit. */

#define QMAJIK_NATIVE_DATA_C041 1
unsigned char chainall_data_anchor[2] = {0x00, 0x00};
#define QMAJIK_ND000_ADDRESS(offset) ((unsigned char near *)chainall_data_anchor + (offset) - 1150)

#define QMAJIK_CHAIN_TRANSLATION_UNIT
#include "lnwide.c"
#undef QMAJIK_PART
#define map_cell leaf_map_cell
#define map_row leaf_map_row
#define map_grid leaf_map_grid
#include "lp041d.c"
#undef QMAJIK_PART
#undef map_grid
#undef map_row
#undef map_cell
#include "mm041d.c"
#undef QMAJIK_PART
#include "remchain.c"
#include "unlrun.c"
#include "actchain.c"
#include "eventdsp.c"

/* ---- next historical module of the C041D translation unit ---- */
#undef QMAJIK_ND000_ADDRESS
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Final contiguous default-frame C041D module run. */

#include "input.c"
#define effect_holder walk_effect_holder
#include "actwalk.c"
#undef effect_holder
