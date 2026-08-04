#include "gstate.h"
/* Map-cell actor detachment and redraw recovered from MAJIK.EXE. */

struct actor_node {
    struct actor_node far *next;
    struct actor_node far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
};

struct map_actor {
    char unused_00[28];
    struct actor_node far *attachments;
    char unused_20[11];
    unsigned char row;
    unsigned char column;
};

struct actor_cell {
    int object_group;
    int actor_group;
    char unused_04[4];
};

struct actor_row {
    struct actor_cell cells[50];
};

struct actor_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

struct actor_display_row {
    struct actor_display_cell cells[50];
};

extern int far display_mode;
#define actor_display \
    (*(struct actor_display_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#define actor_grid \
    (*(struct actor_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#ifdef QMAJIK_NATIVE_DATA_CELL
#define actor_groups (*(struct map_actor far * far * near *)((unsigned char near *)&nd002 + 14))
#else
struct map_actor far * far *actor_groups;
#endif

#define actor_display_enabled \
    (*(int far *)(QMAJIK_GAME_DATA_BASE + 108U))
#define current_actor \
    (*(struct map_actor far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#define view_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define view_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))
#define actor_viewport_size \
    (*(long far *)(QMAJIK_GAME_DATA_BASE + 272U))
#define actor_cell_width \
    (*(int far *)((unsigned char far *)&display_mode + 26U))
#define actor_cell_height \
    (*(int far *)((unsigned char far *)&display_mode + 50U))
#define actor_glyph_text (*(char far *)(QMAJIK_GAME_DATA_BASE + 96U))

extern int visit_owner_actions(void far *actor, int flags);
extern int visit_chained_owner_actions(void far *node, int flags);
extern int path_reaches_coordinate(struct map_actor far *actor,
                                   int row, int column);
extern int position_is_in_view(int row, int column);
extern int map_cell_glyph(int row, int column);
extern void putimage();
extern void moveto();
extern void draw_game_text();
extern int report_cell_group_failure(char far *message);

static char actor_detach_error_text[] = "lmmx";

int detach_actor_from_cell(struct map_actor far *actor)
{
    struct map_actor far *head;
    unsigned int row;
    unsigned int column;
    register int glyph;

    row = actor->row;
    column = actor->column;
    actor_display[actor->row].cells[actor->column].flags |= 1;
    visit_owner_actions(actor, 0x3ee);

    if (actor->attachments != 0) {
        if (actor->attachments->next != 0) {
            actor->attachments->next->row = (unsigned char)row;
            actor->attachments->next->column = (unsigned char)column;
            visit_chained_owner_actions(actor->attachments->next, 0x3ee);
        }
        if (actor->attachments->previous != 0) {
            if (actor->attachments->next != actor->attachments->previous) {
                actor->attachments->previous->row = (unsigned char)row;
                actor->attachments->previous->column = (unsigned char)column;
                visit_chained_owner_actions(actor->attachments->previous,
                                            0x3ee);
            }
        }
    }

    head = actor_groups[
        actor_grid[actor->row].cells[actor->column].actor_group];
    if (head == actor) {
        actor_groups[
            actor_grid[actor->row].cells[actor->column].actor_group] = 0;
        actor_grid[actor->row].cells[actor->column].actor_group = 0;
        actor->row = 0;
        actor->column = 0;

        if (actor_display_enabled != 0) {
            if (current_actor == actor) {
                actor->row = (unsigned char)row;
                actor->column = (unsigned char)column;
            }

            if (path_reaches_coordinate(current_actor, row, column) != 0 &&
                position_is_in_view(row, column) != 0) {
                glyph = map_cell_glyph(row, column);
                actor_display[row].cells[column].glyph = glyph & 0xff;
                putimage(
                    (row - view_row + 1) * actor_cell_width,
                    (column - view_column + 1) * actor_cell_height,
                    actor_viewport_size, 0);
                moveto(
                    (row - view_row + 1) * actor_cell_width,
                    (column - view_column + 1) * actor_cell_height);
                actor_glyph_text = glyph & 0xff;
                draw_game_text(glyph >> 8, &actor_glyph_text);
                actor_display[row].cells[column].flags &= 0xfe;
            }

            if (current_actor == actor) {
                actor->row = 0;
                actor->column = 0;
            }
        }
    } else {
        report_cell_group_failure(actor_detach_error_text);
    }
    return 0;
}
