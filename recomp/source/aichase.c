/* Targeted actor pursuit and retreat choice recovered from MAJIK.EXE. */

extern int __abs__(int value);

struct chase_actor {
    char unused_00[8];
    void far *records;
    struct chase_actor far *target;
    struct chase_actor far *threat;
    void far *definition;
    char unused_18[19];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct chase_definition {
    char unused_00[9];
    unsigned char courage;
};

struct chase_mode {
    char unused_00[18];
    int distance;
};

struct chase_cell {
    int object_group;
    int actor_group;
    char unused_04[4];
};

struct chase_row {
    struct chase_cell cells[50];
};

extern struct chase_actor far *find_chase_record(void far *records,
                                                  int kind);
extern int chase_mode_is_active(struct chase_actor far *actor,
                                struct chase_mode far *mode);
extern void perform_distant_chase(struct chase_actor far *actor,
                                  struct chase_mode far *mode);
extern void resolve_chase_threat(struct chase_actor far *actor);
extern long chase_coordinates_differ(int first_row, int first_column,
                                     int second_row, int second_column);
extern char far *describe_chase_actor(struct chase_actor far *actor);
extern int format_chase_message(char far *destination,
                                char far *format, ...);
extern int display_chase_message(char far *message);
extern void prepare_chase_actor(struct chase_actor far *actor);
extern int select_retreat_cell(struct chase_actor far *actor,
                               int far *row, int far *column);
extern int chase_direction(int row_difference, int column_difference);
extern void move_chase_actor(struct chase_actor far *actor, int direction);
extern void perform_default_chase(struct chase_actor far *actor);

extern struct chase_actor far * far current_actor;
extern struct chase_row far * far chase_grid;
extern struct chase_actor far * far * far chase_actor_groups;
extern char far chase_message[];

char chase_flinch_format[1] = {0};
char chase_missing_actor[1] = {0};

int choose_chase_action(struct chase_actor far *actor,
                        struct chase_mode far *mode)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    struct chase_actor far *selected;
    register int direction;

    row_pointer = &row;
    column_pointer = &column;
    row = column = 0;

    if (find_chase_record(actor->records, 0x89) == 0 ||
        chase_mode_is_active(actor, mode) != 0) {
        if ((actor->row - actor->target->row) *
                (actor->row - actor->target->row) +
            (actor->column - actor->target->column) *
                (actor->column - actor->target->column) > 225) {
            perform_distant_chase(actor, mode);
            goto default_action;
        }
        if ((actor->flags & 1) != 0) {
                if ((selected = actor->threat) != 0) {
                    resolve_chase_threat(actor);
                    if ((selected->flags & 0x80) != 0)
                        actor->threat = 0;
                    if (actor->threat != 0)
                        goto finished;
                    if (chase_coordinates_differ(
                            current_actor->row, current_actor->column,
                            actor->row, actor->column) == 0)
                        goto finished;
                    if (((struct chase_definition far *)actor->definition)
                            ->courage < 10)
                        goto finished;

                    format_chase_message(
                        chase_message, chase_flinch_format,
                        describe_chase_actor(actor));
                    display_chase_message(chase_message);
                    prepare_chase_actor(current_actor);

                    if (select_retreat_cell(current_actor, row_pointer,
                                            column_pointer) != 0) {
                        selected = chase_actor_groups[
                            chase_grid[*row_pointer]
                                .cells[*column_pointer]
                                .actor_group];
                        if (selected == 0) {
                            display_chase_message(chase_missing_actor);
                            goto finished;
                        }
                        if (selected != current_actor && selected != actor)
                            actor->threat = selected;
                        else
                            actor->threat = 0;
                    } else {
                        actor->threat = 0;
                    }
                    goto finished;
                }

                if (__abs__(actor->target->row - actor->row) > mode->distance ||
                    __abs__(actor->target->column - actor->column) >
                        mode->distance) {
                    direction = chase_direction(
                        actor->target->row - actor->row,
                        actor->target->column - actor->column);
                } else {
                    if (__abs__(actor->target->row - actor->row) >=
                            mode->distance &&
                        __abs__(actor->target->column - actor->column) >=
                            mode->distance)
                        goto default_action;
                    direction = chase_direction(
                        actor->row - actor->target->row,
                        actor->column - actor->target->column);
                }
                move_chase_actor(actor, direction);
                goto finished;
        }
    }

default_action:
    perform_default_chase(actor);

finished:
    return 1;
}
