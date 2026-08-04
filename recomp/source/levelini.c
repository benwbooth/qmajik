/* Per-level world and display initialization recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define current_actor (*(struct actor_record far * near *)QMAJIK_ND000_ADDRESS(323))
#define display_updates_enabled (*(int near *)QMAJIK_ND000_ADDRESS(108))
#define panel_mode (*(int near *)QMAJIK_ND000_ADDRESS(284))
#define panel_row (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define panel_column (*(int near *)QMAJIK_ND000_ADDRESS(278))
#else
struct actor_record far *current_actor;
int display_updates_enabled;
int panel_mode;
int panel_row;
int panel_column;
#endif

extern int cleardevice();
extern int draw_dungeon_level_heading();
extern int process_all_stages();
extern int clear_terrain_grid();
extern void generate_level_map(void);
extern int merge_source_lists(int row, int column);
extern int write_message_line(char far *message);
extern int clamp_panel_column(int row);
extern int clamp_panel_row(int column);
extern int redraw_map_viewport();
extern void create_level_effects(void);
extern void refresh_actor_view_edges();

static char deep_dungeon_message[] = "you are deep in the dungeon";

int initialize_level(void)
{
    register int saved_display_updates;

    cleardevice();
    draw_dungeon_level_heading();
    process_all_stages(current_actor);
    saved_display_updates = display_updates_enabled;
    display_updates_enabled = 0;
    clear_terrain_grid();
    generate_level_map();
    merge_source_lists(0, 0);
    draw_dungeon_level_heading();
    write_message_line(deep_dungeon_message);

    panel_mode = 4;
    panel_row = current_actor->row - 12;
    panel_row = clamp_panel_column(panel_row);
    panel_column = current_actor->column - 8;
    panel_column = clamp_panel_row(panel_column);
    redraw_map_viewport(panel_row, panel_column, 1);
    create_level_effects();
    refresh_actor_view_edges(current_actor);
    display_updates_enabled = saved_display_updates;
    return 0;
}
