/* Whole-game storage and subsystem initialization recovered from MAJIK.EXE. */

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

struct gameinit_remote_state {
    char unused_0000[0x1e];
    int value_001e;
    int value_0020;
    char unused_0022[0x190];
    int value_01b2;
    int value_01b4;
    int value_01b6;
    int value_01b8;
    char unused_01ba[4];
    long value_01be;
    long value_01c2;
    int value_01c6;
    long value_01c8;
    long value_01cc;
    long value_01d0;
    long value_01d4;
    int value_01d8;
    int value_01da;
    int value_01dc;
};

struct gameinit_option_state {
    char unused_0000[0x971];
    int enabled;
};

extern struct gameinit_pool_state far gameinit_pools;
extern struct gameinit_buffer_state far gameinit_buffers;
extern struct gameinit_remote_state far gameinit_remote;
extern struct gameinit_option_state far gameinit_options;

extern void far *allocate_game_storage(unsigned long bytes);
extern void gameinit_out_of_memory(void);
extern void initialize_game_buffer(void far *buffer, int bytes);
extern void initialize_graphics_runtime(int mode);
extern void initialize_terminal_state(void);
extern void initialize_world_tables(void);
extern int query_runtime_mode(int first, int second);
extern void apply_runtime_mode(int mode);
extern void initialize_local_runtime(void);
extern void initialize_terminal_resources(void);
extern void initialize_terminal_devices(void);
extern int query_option_state(void);
extern void apply_option_state(int mode);
extern void initialize_external_world(void);
extern void configure_world_mode(int mode);
extern void configure_initial_level(int level, int flags);
extern void create_initial_world(int a, int b, int c, int d, int e,
                                 int f, int g, int time, int kind, int h);
extern void process_world_level(int level);
extern int update_world_level(int level);
extern void finish_world_level(int level);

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
    gameinit_remote.value_01d8 = 0;
    gameinit_remote.value_01da = 0;
    gameinit_remote.value_01dc = 0;
    gameinit_value_00fe = 0;
    gameinit_remote.value_001e = 0;
    gameinit_remote.value_01b2 = 0;
    gameinit_remote.value_01b6 = 0;
    gameinit_remote.value_0020 = 0;
    gameinit_remote.value_01b4 = 0;
    gameinit_remote.value_01b8 = 0;
    gameinit_remote.value_01be = 0L;
    gameinit_remote.value_01c2 = 0L;
    gameinit_remote.value_01d0 = 0L;
    gameinit_remote.value_01c8 = 0L;
    gameinit_remote.value_01cc = 0L;
    gameinit_remote.value_01d4 = 0L;
    gameinit_remote.value_01c6 = 0;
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
