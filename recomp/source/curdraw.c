/* Current-actor view redraw sequence recovered from MAJIK.EXE. */

extern void far * far current_actor;
extern int far view_row;
extern int far view_column;

extern int draw_dungeon_level_heading(void);
extern int process_all_stages(void far *context);
extern int redraw_map_viewport(int row, int column, int force);

void redraw_current_game_screen(int unused)
{
    draw_dungeon_level_heading();
    process_all_stages(current_actor);
    redraw_map_viewport(view_row, view_column, 1);
}
