#include "gstate.h"
/* Positioned-record callback execution recovered from MAJIK.EXE. */

#ifndef QMAJIK_POSEXEC_COMMON
#define QMAJIK_POSEXEC_COMMON

struct position_record {
    struct position_record far *next;
    char unused_04[9];
    unsigned char row;
    unsigned char column;
    char unused_0f;
    unsigned int state;
};

struct position_action {
    char unused_00[8];
    unsigned int definition;
};

struct position_action_definition {
    char unused_00[4];
    unsigned char glyph;
    char unused_05[10];
    int object_handler;
    int actor_handler;
    int position_handler;
    char unused_15[12];
};

struct position_map_cell {
    unsigned int object_group;
    unsigned int actor_group;
    char unused_04[4];
};

typedef struct position_map_cell position_map_row[50];

struct position_display_cell {
    unsigned char glyph;
    unsigned char flags;
};

typedef struct position_display_cell position_display_row[50];

struct position_focus_actor {
    int unused;
};

struct position_shared_state {
    char unused_0000[0x60];
    unsigned char output_glyph;
    char unused_0061[0xa7];
    position_map_row far *map;
    char unused_010c[8];
    int view_row;
    int view_column;
    char unused_0118[0x23];
    position_display_row far *display;
    char unused_013f[4];
    struct position_focus_actor far *focus_actor;
};

struct position_screen_state {
    char unused_0000[0x98b];
    unsigned int row_scale;
    char unused_098d[0x0c];
    int draw_context;
    char unused_099b[8];
    unsigned int column_scale;
};

typedef int (far *position_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define position_action_definitions \
    ((struct position_action_definition near *)QMAJIK_TYPE_BYTES)
#define position_handlers ((position_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct position_action_definition position_action_definitions[177];
position_handler position_handlers[1];
#endif

extern unsigned char actor_detach_error;
extern unsigned char display_mode;
#define position_shared \
    (*(struct position_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define position_screen                                            \
    (*(struct position_screen_state far *)                          \
         ((unsigned char far *)&display_mode - 2417U))
#define position_object_groups \
    (*(void far * far * near *)&actor_detach_error)
#define position_actor_groups \
    (*(void far * far * near *)(&actor_detach_error + 4U))
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern void moveto(int x, int y);
extern void draw_game_text();

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int execute_position_callbacks(struct position_record far *position,
                               struct position_action far *action)
{
    unsigned char glyph;
    void far *actor_record;
    int result;
    register unsigned definition;
    register int row;
    int column;

    if (position->state == 0x80)
        return 0;

    row = position->row;
    column = position->column;
    glyph = position_action_definitions[
        action->definition & 0x7fff].glyph;
    definition = action->definition & 0x7fff;
    result = 0;

    if (glyph != 0 &&
        position_is_in_view(row, column) != 0 &&
        path_reaches_coordinate(position_shared.focus_actor,
                                row, column) != 0) {
        moveto(
            (position->row - position_shared.view_row + 1) *
                position_screen.row_scale,
            (position->column - position_shared.view_column + 1) *
                position_screen.column_scale);
        position_shared.output_glyph = glyph;
        draw_game_text(0, &position_shared.output_glyph);
        position_shared.display[position->row][position->column].glyph =
            position_shared.output_glyph;
        position_shared.display[position->row][position->column].flags |= 1;
    }

    if (position_action_definitions[definition].actor_handler != 0) {
        if ((actor_record = position_actor_groups[
                 position_shared.map[row][column].actor_group]) != 0)
            result = position_handlers[
                position_action_definitions[definition].actor_handler](
                    actor_record, action);
    }

    if (position_action_definitions[definition].object_handler != 0) {
        if ((position = position_object_groups[
                 position_shared.map[row][column].object_group]) != 0)
            result = position_handlers[
                position_action_definitions[definition].object_handler](
                    position, action);
    }

    if (position_action_definitions[definition].position_handler != 0)
        result = position_handlers[
            position_action_definitions[definition].position_handler](
                action, row, column);
    return result;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int execute_cell_position_callbacks(register int row, register int column,
                                    struct position_action far *action)
{
    unsigned char glyph;
    void far *actor_record;
    void far *object_record;
    int result;

    glyph = position_action_definitions[
        action->definition & 0x7fff].glyph;
    if ((position_shared.display[row][column].flags & 2) != 0) {
        if (glyph != 0 &&
            position_is_in_view(row, column) != 0 &&
            path_reaches_coordinate(position_shared.focus_actor,
                                    row, column) != 0) {
            moveto(
                (row - position_shared.view_row + 1) *
                    position_screen.row_scale,
                (column - position_shared.view_column + 1) *
                    position_screen.column_scale);
            position_shared.output_glyph = glyph;
            draw_game_text(position_screen.draw_context,
                           &position_shared.output_glyph);
            position_shared.display[row][column].glyph =
                position_shared.output_glyph;
            position_shared.display[row][column].flags |= 1;
        }

        if (position_action_definitions[
                action->definition & 0x7fff].actor_handler != 0) {
            if ((actor_record = position_actor_groups[
                     position_shared.map[row][column].actor_group]) != 0)
                result = position_handlers[position_action_definitions[
                    action->definition & 0x7fff].actor_handler](
                        actor_record, action);
        }

        if (position_action_definitions[
                action->definition & 0x7fff].object_handler != 0) {
            if ((object_record = position_object_groups[
                     position_shared.map[row][column].object_group]) != 0)
                result = position_handlers[position_action_definitions[
                    action->definition & 0x7fff].object_handler](
                        object_record, action);
        }

        if (position_action_definitions[
                action->definition & 0x7fff].position_handler != 0)
            result = position_handlers[position_action_definitions[
                action->definition & 0x7fff].position_handler](
                    action, row, column);

        position_shared.display[row][column].flags &= 0xfd;
    }
    return result;
}
#endif
