#include "gstate.h"
/* Uppercase-S monster status action recovered from MAJIK.EXE. */

/* Creature record view (recomp/NAMING.md). */
struct status_action_actor {
    struct status_action_actor far *next;       /* +0x00 */
    struct status_action_actor far *previous;   /* +0x04 */
    void far *effects;          /* +0x08: the creature's effect chain */
    struct status_action_actor far *owner;      /* +0x0c */
    char quarry_to_shield[0x1b];        /* +0x10..+0x2a: quarry, stats, pack,
                                           slots, moves and kind bytes */
    unsigned char row;          /* +0x2b */
    unsigned char column;       /* +0x2c */
};

/* Eight-byte grid entry (recomp/NAMING.md). */
struct status_action_cell {
    unsigned int floor_list;    /* +0x00 */
    unsigned int creature_list; /* +0x02: indexes the creature list table */
    unsigned int record_list;   /* +0x04 */
    unsigned int terrain;       /* +0x06 */
};

typedef struct status_action_cell status_action_map_row[50];

/* Game-state view (catalog 11): grid, view corner, hero. */
struct status_action_shared {
    char before_grid[0x108];
    status_action_map_row far *map;     /* +0x108 */
    char region_words[4];               /* +0x10c */
    void far *wipe_image;               /* +0x110 */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char clock_events_messages[0x2b];   /* +0x118 */
    struct status_action_actor far *hero;       /* +0x143 */
};

extern unsigned char floor_list_table;
#define status_action_state \
    (*(struct status_action_shared far *)QMAJIK_GAME_DATA_BASE)
#define status_action_creature_lists \
    (*(struct status_action_actor far * far * far *) \
          (&floor_list_table + 4U))

extern int pick_map_target(struct status_action_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
extern void far *find_visible_actor(int start_row, int start_column,
                                    int target_row, int target_column);
extern void far *find_record_by_kind();
extern int write_message_line(char far *message);
extern int initialize_alternate_text_layout(void);
#ifndef QMAJIK_C38740
extern int draw_monster_status_screen(struct status_action_actor far *actor);
#endif
extern int initialize_graphics_text_layout(void);
extern int redraw_map_viewport(int row, int column, int mode);
#ifndef QMAJIK_C38740
extern int refresh_creature_panel(struct status_action_actor far *actor);
#endif
extern int draw_dungeon_level_heading(void);

#ifndef QMAJIK_C38740_DATA_OWNER
static char status_action_no_monster[] = "can't see a monster there!";
static char status_action_no_knowledge[] =
    "you don't have the Knowledge yet!";
#endif

/* The S (monster status) action: pick a target square and require a
   visible creature there; its status screen shows when it is the hero,
   one of the hero's own (owner == hero), or the hero holds the
   Knowledge (a kind-0xa8 effect).  Afterwards the map view, panel
   lines and level heading are redrawn. */
int action_s_upper(struct status_action_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        actor = status_action_creature_lists[
            status_action_state.map[*row_pointer][*column_pointer].creature_list];
        if (actor == 0 ||
            find_visible_actor(status_action_state.hero->row,
                               status_action_state.hero->column,
                               actor->row, actor->column) == 0) {
            write_message_line(status_action_no_monster);
        } else {
            if (actor == status_action_state.hero ||
                actor->owner == status_action_state.hero ||
                find_record_by_kind(
                    status_action_state.hero->effects, 0xa8) != 0) {
                initialize_alternate_text_layout();
                draw_monster_status_screen(actor);
                initialize_graphics_text_layout();
                redraw_map_viewport(status_action_state.view_top,
                                    status_action_state.view_left, 1);
                refresh_creature_panel(status_action_state.hero);
                draw_dungeon_level_heading();
            } else {
                write_message_line(status_action_no_knowledge);
            }
        }
    }
    return 0;
}
