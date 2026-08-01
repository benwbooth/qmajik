/* Per-level world and display initialization recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct actor_record far *current_actor;
int display_updates_enabled;
int panel_mode;
int panel_row;
int panel_column;

extern void closegraph(void);
extern void initialize_display(void);
extern void focus_display_on(struct actor_record far *actor);
extern void clear_terrain_grid(void);
extern void generate_level_map(void);
extern int merge_source_lists(int row, int column);
extern void display_action_message(char far *message);
extern int clamp_panel_row(int row);
extern int clamp_panel_column(int column);
extern void draw_map_panel(int row, int column, int mode);
extern void create_level_effects(void);
extern void update_actor_for_level(struct actor_record far *actor);

static char deep_dungeon_message[] = "you are deep in the dungeon";

int initialize_level(void)
{
    register int saved_display_updates;

    closegraph();
    initialize_display();
    focus_display_on(current_actor);
    saved_display_updates = display_updates_enabled;
    display_updates_enabled = 0;
    clear_terrain_grid();
    generate_level_map();
    merge_source_lists(0, 0);
    initialize_display();
    display_action_message(deep_dungeon_message);

    panel_mode = 4;
    panel_row = current_actor->row - 12;
    panel_row = clamp_panel_row(panel_row);
    panel_column = current_actor->column - 8;
    panel_column = clamp_panel_column(panel_column);
    draw_map_panel(panel_row, panel_column, 1);
    create_level_effects();
    update_actor_for_level(current_actor);
    display_updates_enabled = saved_display_updates;
    return 0;
}
