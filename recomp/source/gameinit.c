/* Whole-game storage and subsystem initialization recovered from MAJIK.EXE. */

#define QMAJIK_NATIVE_DATA_C041 1

/*
 * Initialized globals at offsets 10..35 of the original D40570 data group.
 * Keeping these fields together preserves Turbo C's original declaration
 * order: the view dimensions are followed by the column-direction table.
 */
struct gameinit_data_prefix {
    int maximum_map_extent;
    int view_width;
    int view_height;
    int direction_columns[10];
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

/* Historical external names recovered from the linked call/data targets. */
#define allocate_game_storage farmalloc
#define gameinit_out_of_memory reset_and_select_mode_one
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

struct gameinit_cell {
    unsigned object_group;
    unsigned actor_group;
    unsigned field_group;
    int kind;
};

typedef struct gameinit_cell gameinit_map_row[50];

struct gameinit_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct gameinit_display_cell gameinit_display_row[50];

struct gameinit_pool_state {
    char unused_0000[0xa];
    void far * far *object_groups;
    void far * far *actor_groups;
    void far * far *record_groups;
};

struct gameinit_buffer_state {
    char unused_0000[0x423a];
    void far *buffers[40];
};

struct gameinit_option_state {
    char unused_0000[0x971];
    int enabled;
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
#define gameinit_options                                            \
    (*(struct gameinit_option_state far *)                           \
         ((unsigned char far *)&display_mode - 2417U))
#define gameinit_pools \
    (*(struct gameinit_pool_state far *) \
          ((unsigned char far *)&actor_detach_error - 10U))
#define gameinit_buffers \
    (*(struct gameinit_buffer_state far *) \
          ((unsigned char far *)&nd003a - 10U))
extern int common_allocated_count;
extern int common_free_count;
extern int record_24_allocated_count;
extern int record_24_free_count;
extern int large_record_allocated_count;
extern int large_record_free_count;
extern int recycle_count;
extern int pooled_node_count;
extern int released_large_count;
extern int saved_bundle_count;
extern long common_free_head;
extern long record_24_free_head;
extern long large_record_free_head;
extern long recycle_head;
extern long pooled_node_head;
extern long released_large_head;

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
#define gameinit_width (*(int near *)QMAJIK_ND000_ADDRESS(12))
#define gameinit_height (*(int near *)QMAJIK_ND000_ADDRESS(14))
#define gameinit_active (*(int near *)QMAJIK_ND000_ADDRESS(108))
#define gameinit_value_00fe (*(int near *)QMAJIK_ND000_ADDRESS(254))
#define gameinit_map (*(gameinit_map_row far * near *)QMAJIK_ND000_ADDRESS(264))
#define gameinit_display_mode (*(int near *)QMAJIK_ND000_ADDRESS(284))
#define gameinit_level (*(int near *)QMAJIK_ND000_ADDRESS(286))
#define gameinit_start_level (*(int near *)QMAJIK_ND000_ADDRESS(288))
#define gameinit_value_0123 (*(int near *)QMAJIK_ND000_ADDRESS(291))
#define gameinit_value_0125 (*(int near *)QMAJIK_ND000_ADDRESS(293))
#define gameinit_value_0127 (*(int near *)QMAJIK_ND000_ADDRESS(295))
#define gameinit_value_0131 (*(long near *)QMAJIK_ND000_ADDRESS(305))
#define gameinit_value_0135 (*(long near *)QMAJIK_ND000_ADDRESS(309))
#define gameinit_value_0139 (*(int near *)QMAJIK_ND000_ADDRESS(313))
#define gameinit_display (*(gameinit_display_row far * near *)QMAJIK_ND000_ADDRESS(315))
#define gameinit_value_013f (*(long near *)QMAJIK_ND000_ADDRESS(319))
#define gameinit_current_actor (*(long near *)QMAJIK_ND000_ADDRESS(323))
#else
int gameinit_width;
int gameinit_height;
int gameinit_active;
int gameinit_value_00fe;
gameinit_map_row far *gameinit_map;
int gameinit_display_mode;
int gameinit_level;
int gameinit_start_level;
int gameinit_value_0123;
int gameinit_value_0125;
int gameinit_value_0127;
long gameinit_value_0131;
long gameinit_value_0135;
int gameinit_value_0139;
gameinit_display_row far *gameinit_display;
long gameinit_value_013f;
long gameinit_current_actor;
#endif

void main(void)
{
    int update_result;
    register int row;
    register int column;

    gameinit_map = (gameinit_map_row far *)allocate_game_storage(40000L);
    if (gameinit_map == 0)
        gameinit_out_of_memory();

    for (row = 0; row < 100; row++) {
        for (column = 0; column < 50; column++) {
            gameinit_map[row][column].actor_group = 0;
            gameinit_map[row][column].object_group = 0;
            gameinit_map[row][column].field_group = 0;
            gameinit_map[row][column].kind = 0;
        }
    }

    gameinit_display =
        (gameinit_display_row far *)allocate_game_storage(10000L);
    if (gameinit_display == 0)
        gameinit_out_of_memory();

    for (row = 0; row < 100; row++) {
        for (column = 0; column < 50; column++) {
            gameinit_display[row][column].glyph = 0x20;
            gameinit_display[row][column].flags = 0;
        }
    }

    gameinit_pools.object_groups =
        (void far * far *)allocate_game_storage(1200L);
    if (gameinit_pools.object_groups == 0)
        gameinit_out_of_memory();
    for (row = 0; row < 300; row++)
        gameinit_pools.object_groups[row] = 0;

    gameinit_pools.actor_groups =
        (void far * far *)allocate_game_storage(260L);
    if (gameinit_pools.actor_groups == 0)
        gameinit_out_of_memory();
    for (row = 0; row < 65; row++)
        gameinit_pools.actor_groups[row] = 0;

    gameinit_pools.record_groups =
        (void far * far *)allocate_game_storage(4000L);
    if (gameinit_pools.record_groups == 0)
        gameinit_out_of_memory();
    for (row = 0; row < 1000; row++)
        gameinit_pools.record_groups[row] = 0;

    for (row = 9; row < 40; row++) {
        gameinit_buffers.buffers[row] = allocate_game_storage(40L);
        initialize_game_buffer(gameinit_buffers.buffers[row], 40);
    }

    initialize_graphics_runtime(1);
    gameinit_value_0127 = 0;
    common_free_count = 0;
    record_24_free_count = 0;
    large_record_free_count = 0;
    gameinit_value_00fe = 0;
    recycle_count = 0;
    pooled_node_count = 0;
    released_large_count = 0;
    common_allocated_count = 0;
    record_24_allocated_count = 0;
    large_record_allocated_count = 0;
    common_free_head = 0L;
    record_24_free_head = 0L;
    large_record_free_head = 0L;
    recycle_head = 0L;
    pooled_node_head = 0L;
    released_large_head = 0L;
    saved_bundle_count = 0;
    gameinit_value_0125 = 0;
    gameinit_value_0123 = 0;
    gameinit_value_0131 = 0L;
    gameinit_value_013f = 0L;
    gameinit_current_actor = 0L;
    gameinit_width = 0x10;
    gameinit_height = 0x18;
    gameinit_display_mode = 4;

    initialize_terminal_state();
    initialize_world_tables();
    apply_runtime_mode(query_runtime_mode(0, 0));
    initialize_local_runtime();
    initialize_terminal_resources();
    initialize_terminal_devices();

    gameinit_level = 0;
    gameinit_value_0139 = 0;
    gameinit_start_level = 0x4b;
    gameinit_active = 0;
    if (gameinit_options.enabled == 1) {
        if (query_option_state() == 1 || query_option_state() == 2)
            apply_option_state(9);
    }
    initialize_external_world();
    apply_option_state(0);
    configure_initial_level(gameinit_start_level, 0);
    create_initial_world(0, 0, 0, 0, 0, 0, 0, 5000, 0xb1, 0);
    gameinit_active = 1;

    for (;;) {
        process_world_level(gameinit_level);
        update_result = update_world_level(gameinit_level);
        gameinit_level++;
        finish_world_level(gameinit_level);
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
struct record_words;
struct view_record;
struct event_record;
extern void far *find_record_by_key_8();
extern struct record_words far *create_at_head_8();
extern struct event_record far *allocate_event_record();
extern int prepend_link();
extern int record_is_in_view(struct view_record far *record);
extern int far draw_game_text(int mode, char far *text);
extern void far moveto();
extern void far putimage();
extern int draw_layered_viewport_border();
extern int process_all_stages();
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
#define action_owner walk_action_owner
#include "actwalk.c"
#undef action_owner
