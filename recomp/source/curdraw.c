#include "gstate.h"
/* Current-actor view redraw sequence recovered from MAJIK.EXE. */

#define current_actor (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))

extern int draw_dungeon_level_heading(void);
extern int process_all_stages(void far *context);
extern int redraw_map_viewport(int row, int column, int force);

void redraw_current_game_screen(int unused)
{
    draw_dungeon_level_heading();
    process_all_stages(current_actor);
    redraw_map_viewport(view_row, view_column, 1);
}
