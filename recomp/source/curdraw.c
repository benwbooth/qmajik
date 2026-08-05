#include "qapi.h"
#include "gstate.h"
/* Current-actor view redraw sequence recovered from MAJIK.EXE. */

#define current_actor (*(void far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))

#ifndef __clang__
extern int draw_dungeon_level_heading(void);
#endif
#ifndef __clang__
extern int refresh_creature_panel(void far *context);
#endif
#ifndef __clang__
extern int redraw_map_viewport(int row, int column, int force);
#endif

/* Redraw the whole play screen: the dungeon heading, every panel stage
   for the hero (+0x143), and a forced map redraw at the view corner
   (+0x114/+0x116). The argument is never read. */
void redraw_current_game_screen(int redraw_reason)
{
    draw_dungeon_level_heading();
    refresh_creature_panel(current_actor);
    redraw_map_viewport(view_row, view_column, 1);
}
