#include "gstate.h"
/* Map-cell actor insertion and display update recovered from MAJIK.EXE. */

struct added_node {
    struct added_node far *next;
    struct added_node far *previous;
    char unused_08[5];
    unsigned char row;
    unsigned char column;
    char unused_0f[5];
    void far *records;
};

struct added_actor {
    struct added_actor far *next;
    struct added_actor far *previous;
    void far *records;
    struct added_actor far *linked_actor;
    char unused_10[0x0c];
    struct added_node far *attachments;
    char unused_20[0x0b];
    unsigned char row;
    unsigned char column;
    unsigned char display_flags;
    unsigned char glyph;
    char unused_2f;
    unsigned char flags;
};

struct added_cell {
    unsigned int object_group;
    unsigned int actor_group;
    unsigned int field_group;
    unsigned int terrain_definition;
};

typedef struct added_cell added_map_row[50];

struct added_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct added_display_cell added_display_row[50];

struct added_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0x0b];
    int display_enabled;
    char unused_006e[0x9a];
    added_map_row far *map;
    char unused_010c[4];
    long viewport_dimensions;
    int viewport_row;
    int viewport_column;
    char unused_0118[0x23];
    added_display_row far *display;
    char unused_013f[4];
    struct added_actor far *current_actor;
};

extern unsigned char nd001a;
extern int far display_mode;
extern int far display_value_09a1;
extern int far display_value_09ad;
#define added_shared \
    (*(struct added_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NATIVE_DATA_CELL
#define added_object_groups (*(struct added_node far * far * near *)((unsigned char near *)&nd002 + 10))
#define added_actor_groups (*(struct added_actor far * far * near *)((unsigned char near *)&nd002 + 14))
#define added_field_groups (*(struct added_node far * far * near *)((unsigned char near *)&nd002 + 18))
#else
struct added_node far * far *added_object_groups;
struct added_actor far * far *added_actor_groups;
struct added_node far * far *added_field_groups;
#endif

#define added_cell_width \
    (*(int far *)((unsigned char far *)&display_mode + 26U))
#define added_cell_height \
    (*(int far *)((unsigned char far *)&display_mode + 50U))
#define added_current_color display_value_09ad
#define added_other_color display_value_09a1
#define added_group_error (*(char far * far *)(&nd001a + 42U))

extern int report_cell_group_failure(char far *message);
extern int visit_owner_actions(void far *actor, int kind);
extern int visit_chained_owner_actions(void far *node, int kind);
extern int find_visible_actor(int first_row, int first_column,
                              int second_row, int second_column);
extern int position_is_in_view(int row, int column);
extern void putimage();
extern void moveto();
extern int random_below(int upper);
extern void draw_game_text();
extern void visit_action_nodes(void far *records, int kind,
                               struct added_actor far *actor);

static char occupied_actor_group_error[] = "pm1";

int add_actor_to_cell(int row, int column,
                      struct added_actor far *actor)
{
    struct added_node far *cursor;
    struct added_node far *field;
    register int value;

    added_shared.display[row][column].flags |= 1;

    if (added_shared.map[row][column].actor_group == 0) {
        value = 1;
        while (added_actor_groups[value] != 0 && value < 65)
            ++value;
        if (value < 65) {
            added_shared.map[row][column].actor_group = value;
            added_actor_groups[value] = actor;
        } else {
            report_cell_group_failure(added_group_error);
        }
    } else {
        report_cell_group_failure(occupied_actor_group_error);
    }

    actor->column = (unsigned char)column;
    actor->row = (unsigned char)row;
    visit_owner_actions(actor, 0x3f0);

    if (actor->attachments != 0) {
        if (actor->attachments->next != 0) {
            actor->attachments->next->row = (unsigned char)row;
            actor->attachments->next->column = (unsigned char)column;
            visit_chained_owner_actions(actor->attachments->next, 0x3f0);
        }
        if (actor->attachments->previous != 0) {
            if (actor->attachments->next != actor->attachments->previous) {
                actor->attachments->previous->row = (unsigned char)row;
                actor->attachments->previous->column = (unsigned char)column;
                visit_chained_owner_actions(actor->attachments->previous,
                                            0x3f0);
            }
        }
    }

    if (added_shared.display_enabled != 0) {
        if (find_visible_actor(
                added_shared.current_actor->row,
                added_shared.current_actor->column,
                actor->row, actor->column) != 0 &&
            position_is_in_view(actor->row, actor->column) != 0) {
            if (actor->linked_actor != 0 ||
                added_shared.current_actor == actor)
                value = added_current_color;
            else
                value = added_other_color;

            putimage(
                (actor->row - added_shared.viewport_row + 1) *
                    added_cell_width,
                (actor->column - added_shared.viewport_column + 1) *
                    added_cell_height,
                added_shared.viewport_dimensions, 0);
            moveto(
                (actor->row - added_shared.viewport_row + 1) *
                    added_cell_width,
                (actor->column - added_shared.viewport_column + 1) *
                    added_cell_height);

            if ((added_shared.current_actor->display_flags & 0x10) != 0)
                added_shared.output_glyph =
                    (unsigned char)(random_below(0x3a) + 0x40);
            else
                added_shared.output_glyph = actor->glyph;
            draw_game_text(0, &added_shared.output_glyph);
            added_shared.display[actor->row][actor->column].flags &= 0xfe;
            added_shared.display[actor->row][actor->column].glyph =
                actor->glyph;
        }

        if ((actor->flags & 0x10) == 0 &&
            (actor->flags & 0x20) == 0) {
            cursor = added_object_groups[
                added_shared.map[row][column].object_group];
            while (cursor != 0) {
                if (added_shared.current_actor == actor)
                    visit_action_nodes(cursor->records, 0x45e, actor);
                visit_action_nodes(cursor->records, 0x3f1, actor);
                cursor = cursor->next;
            }

            field = added_field_groups[
                added_shared.map[row][column].field_group];
            if (field != 0) {
                if (added_shared.current_actor == actor)
                    visit_action_nodes(field, 0x45e, actor);
                visit_action_nodes(field, 0x3f1, actor);
            }
        }
    }
    return 0;
}
