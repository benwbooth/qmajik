/* Per-level world and display initialization recovered from MAJIK.EXE (MAJIK+0x4657). */

/* Creature record view; only the hero's square is read here. */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;               /* +0x08 */
    unsigned int flags_word;         /* +0x0c */
    unsigned int tag;                /* +0x0e */
    void far *quarry;                /* +0x10 */
    void far *stats;                 /* +0x14 */
    int cleared_on_reuse[2];         /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                 /* +0x1c */
    void far *pending_action;        /* +0x20 */
    int stored_moves;                /* +0x24 */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28 */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b: the square it stands on */
    unsigned char column;            /* +0x2c */
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define current_actor (*(struct actor_record far * near *)QMAJIK_ND000_ADDRESS(323))
#define display_updates_enabled (*(int near *)QMAJIK_ND000_ADDRESS(108))
#define level_scroll_margin (*(int near *)QMAJIK_ND000_ADDRESS(284))
#define level_view_top (*(int near *)QMAJIK_ND000_ADDRESS(276))
#define level_view_left (*(int near *)QMAJIK_ND000_ADDRESS(278))
#else
struct actor_record far *current_actor;  /* 0x406B3: the hero */
int display_updates_enabled;   /* 0x405DC: zero while the dungeon view is off screen */
int level_scroll_margin;       /* 0x4068C: view edge margin */
int level_view_top;            /* 0x40684: first map row the view shows */
int level_view_left;           /* 0x40686: first map column shown */
#endif

extern int cleardevice();
extern int draw_dungeon_level_heading();
extern int process_all_stages();
extern int clear_terrain_grid();
extern void generate_level_map(void);
extern int merge_source_lists(int row, int column);
extern int write_message_line(char far *message);
extern int clamp_panel_column(int row);      /* caps a view row at 76 */
extern int clamp_panel_row(int column);      /* caps a view column at 34 */
extern int redraw_map_viewport();
extern void create_level_effects(void);
extern void refresh_actor_view_edges();

static char deep_dungeon_message[] = "you are deep in the dungeon";

/* initialize_level (MAJIK+0x4657): clears the screen and terrain grid,
   generates the level map with display updates off, then recentres the
   view on the hero (twelve rows and eight columns of margin), redraws
   it, and spawns the level's effects. */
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

    level_scroll_margin = 4;
    level_view_top = current_actor->row - 12;
    level_view_top = clamp_panel_column(level_view_top);
    level_view_left = current_actor->column - 8;
    level_view_left = clamp_panel_row(level_view_left);
    redraw_map_viewport(level_view_top, level_view_left, 1);
    create_level_effects();
    refresh_actor_view_edges(current_actor);
    display_updates_enabled = saved_display_updates;
    return 0;
}
