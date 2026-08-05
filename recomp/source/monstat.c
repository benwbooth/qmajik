#include "qapi.h"
#include "gstate.h"
/* Monster-status command. Recovered from MAJIK.EXE. */
/* Uppercase-S monster status action recovered from MAJIK.EXE. */

typedef qmajik_actor status_action_actor;

extern unsigned char floor_list_table;
#define status_action_map \
    ((qmajik_index_row far *)shared_game_state.grid)
#define status_action_creature_lists \
    (*(status_action_actor far * far * far *) \
          (&floor_list_table + 4U))

#ifndef __clang__
extern int pick_map_target(status_action_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
#endif
#ifndef __clang__
extern void far *find_visible_actor(int start_row, int start_column,
                                    int target_row, int target_column);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int initialize_alternate_text_layout(void);
#endif
#ifndef QMAJIK_STATUS_VIEW_TRANSLATION_UNIT
#ifndef __clang__
extern int draw_monster_status_screen(status_action_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int initialize_graphics_text_layout(void);
#endif
#ifndef __clang__
extern int redraw_map_viewport(int row, int column, int mode);
#endif
#ifndef QMAJIK_STATUS_VIEW_TRANSLATION_UNIT
#ifndef __clang__
extern int refresh_creature_panel(status_action_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int draw_dungeon_level_heading(void);
#endif

#ifndef QMAJIK_STATUS_VIEW_DATA_OWNER
static char status_action_no_monster[] = "can't see a monster there!";
static char status_action_no_knowledge[] =
    "you don't have the Knowledge yet!";
#endif

/* The S (monster status) action: pick a target square and require a
   visible creature there; its status screen shows when it is the hero,
   one of the hero's own (owner == hero), or the hero holds the
   Knowledge (a kind-0xa8 effect).  Afterwards the map view, panel
   lines and level heading are redrawn. */
int show_monster_status(status_action_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        actor = status_action_creature_lists[
            status_action_map[*row_pointer][*column_pointer].creature];
        if (actor == 0 ||
            find_visible_actor(shared_game_state.hero->row,
                               shared_game_state.hero->column,
                               actor->row, actor->column) == 0) {
            write_message_line(status_action_no_monster);
        } else {
            if (actor == shared_game_state.hero ||
                actor->leader == shared_game_state.hero ||
                find_record_by_kind(
                    shared_game_state.hero->effects,
                    QMAJIK_EFFECT_MONSTER_KNOWLEDGE) != 0) {
                initialize_alternate_text_layout();
                draw_monster_status_screen(actor);
                initialize_graphics_text_layout();
                redraw_map_viewport(shared_game_state.view_top,
                                    shared_game_state.view_left, 1);
                refresh_creature_panel(shared_game_state.hero);
                draw_dungeon_level_heading();
            } else {
                write_message_line(status_action_no_knowledge);
            }
        }
    }
    return 0;
}

#undef status_action_map
