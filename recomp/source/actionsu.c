#include "gstate.h"
/* Uppercase-S monster status action recovered from MAJIK.EXE. */

struct status_action_actor {
    char unused_0000[8];
    void far *effects;
    struct status_action_actor far *owner;
    char unused_0010[0x1b];
    unsigned char row;
    unsigned char column;
};

struct status_action_cell {
    unsigned int objects;
    unsigned int actors;
    unsigned int fields;
    unsigned int terrain;
};

typedef struct status_action_cell status_action_map_row[50];

struct status_action_shared {
    char unused_0000[0x108];
    status_action_map_row far *map;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x2b];
    struct status_action_actor far *current_actor;
};

extern unsigned char actor_detach_error;
#define glyph_shared \
    (*(struct status_action_shared far *)QMAJIK_GAME_DATA_BASE)
#define glyph_actor_lists \
    (*(struct status_action_actor far * far * far *) \
          (&actor_detach_error + 4U))

extern int pick_map_target(struct status_action_actor far *actor,
                           unsigned int far *row,
                           unsigned int far *column);
extern void far *find_visible_actor(int start_row, int start_column,
                                    int target_row, int target_column);
extern void far *find_record_by_key_8();
extern int write_message_line(char far *message);
extern int initialize_alternate_text_layout(void);
#ifndef QMAJIK_C38740
extern int draw_monster_status_screen(struct status_action_actor far *actor);
#endif
extern int initialize_graphics_text_layout(void);
extern int redraw_map_viewport(int row, int column, int mode);
#ifndef QMAJIK_C38740
extern int process_all_stages(struct status_action_actor far *actor);
#endif
extern int draw_dungeon_level_heading(void);

#ifndef QMAJIK_C38740_DATA_OWNER
static char status_action_no_monster[] = "can't see a monster there!";
static char status_action_no_knowledge[] =
    "you don't have the Knowledge yet!";
#endif

int action_s_upper(struct status_action_actor far *actor)
{
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) != 0) {
        actor = glyph_actor_lists[
            glyph_shared.map[*row_pointer][*column_pointer].actors];
        if (actor == 0 ||
            find_visible_actor(glyph_shared.current_actor->row,
                               glyph_shared.current_actor->column,
                               actor->row, actor->column) == 0) {
            write_message_line(status_action_no_monster);
        } else {
            if (actor == glyph_shared.current_actor ||
                actor->owner == glyph_shared.current_actor ||
                find_record_by_key_8(
                    glyph_shared.current_actor->effects, 0xa8) != 0) {
                initialize_alternate_text_layout();
                draw_monster_status_screen(actor);
                initialize_graphics_text_layout();
                redraw_map_viewport(glyph_shared.view_row,
                                    glyph_shared.view_column, 1);
                process_all_stages(glyph_shared.current_actor);
                draw_dungeon_level_heading();
            } else {
                write_message_line(status_action_no_knowledge);
            }
        }
    }
    return 0;
}
