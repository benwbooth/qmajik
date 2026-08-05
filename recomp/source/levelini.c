#include "qapi.h"
#include "gstate.h"
/* Per-level world and display initialization recovered from MAJIK.EXE (MAJIK+0x4657). */

enum qmajik_level_view_rule {
    QMAJIK_LEVEL_VIEW_ROW_MARGIN = 12,
    QMAJIK_LEVEL_VIEW_COLUMN_MARGIN = 8,
    QMAJIK_LEVEL_REDRAW_MODE = 1
};

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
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
#else
qmajik_actor far *current_actor;  /* 0x406B3: the hero */
int display_updates_enabled;   /* 0x405DC: zero while the dungeon view is off screen */
int level_scroll_margin;       /* 0x4068C: view edge margin */
int level_view_top;            /* 0x40684: first map row the view shows */
int level_view_left;           /* 0x40686: first map column shown */
#endif

#ifndef __clang__
extern int cleardevice();
#endif
#ifndef __clang__
extern int draw_dungeon_level_heading();
#endif
#ifndef __clang__
extern int refresh_creature_panel();
#endif
#ifndef __clang__
extern int clear_terrain_grid();
#endif
#ifndef __clang__
extern void generate_level_map(void);
#endif
#ifndef __clang__
extern int replant_party(int row, int column);
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int clamp_panel_column(int row);      /* caps a view row at 76 */
#endif
#ifndef __clang__
extern int clamp_panel_row(int column);      /* caps a view column at 34 */
#endif
#ifndef __clang__
extern int redraw_map_viewport();
#endif
#ifndef __clang__
extern void ensure_level_events(void);
#endif
#ifndef __clang__
extern void refresh_actor_view_edges();
#endif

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
