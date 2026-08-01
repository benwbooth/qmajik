/* Positioned-record callback execution recovered from MAJIK.EXE. */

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

struct position_action_definition position_action_definitions[177];
position_handler position_handlers[1];

extern struct position_shared_state position_shared;
extern struct position_screen_state position_screen;
extern void far * far *position_object_groups;
extern void far * far *position_actor_groups;
extern int position_is_visible(int row, int column);
extern int position_is_in_sight(struct position_focus_actor far *actor,
                                int row, int column);
extern void move_position_cursor(int x, int y);
extern void draw_position_glyph(int context, unsigned char far *glyph);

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
        position_is_visible(row, column) != 0 &&
        position_is_in_sight(position_shared.focus_actor,
                             row, column) != 0) {
        move_position_cursor(
            (position->row - position_shared.view_row + 1) *
                position_screen.row_scale,
            (position->column - position_shared.view_column + 1) *
                position_screen.column_scale);
        position_shared.output_glyph = glyph;
        draw_position_glyph(0, &position_shared.output_glyph);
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
            position_is_visible(row, column) != 0 &&
            position_is_in_sight(position_shared.focus_actor,
                                 row, column) != 0) {
            move_position_cursor(
                (row - position_shared.view_row + 1) *
                    position_screen.row_scale,
                (column - position_shared.view_column + 1) *
                    position_screen.column_scale);
            position_shared.output_glyph = glyph;
            draw_position_glyph(position_screen.draw_context,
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
