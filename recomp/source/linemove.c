/* Grid-line actor movement and collision dispatch recovered from MAJIK.EXE. */

struct line_actor {
    char unused_00[11];
    unsigned char level;
    char unused_0c[31];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    unsigned char view_kind;
    char unused_2f;
    unsigned char state;
};

struct line_record {
    struct line_record far *next;
    char unused_04[4];
    int kind;
    char unused_0a[8];
    int amount;
};

struct line_cell {
    int object_group;
    int actor_group;
    char unused_04[4];
};

struct line_row {
    struct line_cell cells[50];
};

extern struct line_actor far * far line_current_actor;
extern struct line_row far * far line_map;
extern unsigned long far *line_actor_groups;
extern unsigned long far *line_object_groups;

extern struct line_actor far *select_line_actor(
    int first_row, int first_column, int second_row, int second_column);
extern void set_line_mode(int mode);
extern int line_position_is_passable(int row, int column);
extern void detach_line_actor(struct line_actor far *actor);
extern void add_line_actor(int row, int column,
                           struct line_actor far *actor);
extern void collide_line_actors(struct line_actor far *actor,
                                unsigned long other);
extern void collide_line_object(struct line_actor far *actor,
                                unsigned long object);
extern void apply_line_record(struct line_actor far *actor,
                              struct line_record far *record);
extern int line_actor_needs_centering(struct line_actor far *actor);
extern void center_line_view(int row, int column, int first,
                             int second, int view_kind);
extern void prepare_line_actor(struct line_actor far *actor);
extern void finish_special_line_actor(struct line_actor far *actor);
extern int __abs__(int value);

int move_actor_along_line(struct line_actor far *actor,
                          struct line_record far *record)
{
    int remaining;
    unsigned long cell_actor;
    unsigned long cell_object;
    struct line_record far *target;
    int target_row;
    int target_column;
    int saved_row;
    int saved_column;
    int row_difference;
    int column_difference;
    int absolute_row;
    int absolute_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction_mode;
    int original_row;
    int original_column;
    register int row;
    register int column;

    row = actor->row;
    original_row = saved_row = row;
    column = actor->column;
    original_column = saved_column = column;

    if (record->kind == 11) {
        if (record->amount == 0)
            return 0;
        remaining = record->amount / 10;
    }

    if (select_line_actor(
            line_current_actor->row, line_current_actor->column,
            actor->row, actor->column) != 0)
        set_line_mode(10);

    target = record->next;
    target_row = target->amount >> 8;
    target_column = target->amount & 0xff;
    row_difference = target_row - row;
    column_difference = target_column - column;
    absolute_row = __abs__(row_difference);
    absolute_column = __abs__(column_difference);
    row_step = row_difference > 0 ? 1 : -1;
    column_step = column_difference > 0 ? 1 : -1;
    line_constant = column_difference * row * -1 +
                    row_difference * column;

    if (absolute_row == absolute_column)
        direction_mode = 1;
    if (absolute_column > absolute_row)
        direction_mode = 8;
    if (absolute_row > absolute_column)
        direction_mode = 16;
    if (absolute_row == 0)
        direction_mode = 2;
    if (absolute_column == 0)
        direction_mode = 4;

    absolute_row = row_difference;
    absolute_column = column_difference;

    while (row_difference != 0 || column_difference != 0) {
        switch (direction_mode) {
    case 1:
        row += row_step;
    case 2:
        column += column_step;
        break;
    case 4:
        row += row_step;
        break;
    case 8:
        column += column_step;
        row = (line_constant - absolute_row * column) /
              (absolute_column * -1);
        break;
    case 16:
        row += row_step;
        column = (absolute_column * row + line_constant) /
                 absolute_row;
        break;
        }

        if (line_position_is_passable(row, column) == 0) {
            if (original_row != saved_row ||
                original_column != saved_column) {
                detach_line_actor(actor);
                add_line_actor(saved_row, saved_column, actor);
            }

            if ((cell_actor = line_actor_groups[
                     line_map[row].cells[column].actor_group]) != 0) {
                collide_line_actors(actor, cell_actor);
                goto collision_complete;
            }

            if ((cell_object = line_object_groups[
                     line_map[row].cells[column].object_group]) != 0 &&
                ((struct line_actor far *)cell_object)->level >= 50) {
                collide_line_object(actor, cell_object);
collision_complete:
                if ((actor->flags & 0x80) != 0)
                    return 0;
            }

            apply_line_record(actor, record);
            return 0;
        }

        saved_row = row;
        saved_column = column;
        if ((actor->flags & 0x80) != 0)
            return 0;
        if (remaining-- <= 0)
            break;
        row_difference = target_row - row;
        column_difference = target_column - column;
    }

    if (original_row != row || original_column != column) {
        detach_line_actor(actor);
        add_line_actor(row, column, actor);
    }
    apply_line_record(actor, record);

    if (line_current_actor == actor) {
        if (line_actor_needs_centering(actor) == 0)
            center_line_view(actor->row, actor->column, 0, 4,
                             actor->view_kind);
        prepare_line_actor(actor);
    }
    if ((actor->state & 0x40) != 0)
        finish_special_line_actor(actor);
    return 0;
}
