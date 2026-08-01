/* Actor jump action recovered from MAJIK.EXE. */

struct jump_stats {
    char unused_00[6];
    unsigned char strength;
    unsigned char resistance;
};

struct jump_actor {
    char unused_00[8];
    void far *effects;
    char unused_0c[4];
    struct jump_actor far *target;
    struct jump_stats far *stats;
    char unused_18[0x0c];
    int accumulated_value;
    char unused_26[4];
    unsigned char level;
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char flags;
};

struct jump_record {
    char unused_00[0x0c];
    unsigned int flags;
};

struct jump_cell {
    unsigned int object_group;
    unsigned int actor_group;
    unsigned int field_group;
    unsigned int terrain_definition;
};

typedef struct jump_cell jump_row[50];

struct jump_shared_state {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0xd0];
    jump_row far *map;
    char unused_010c[0x37];
    struct jump_actor far *current_actor;
};

extern struct jump_shared_state jump_shared;
extern struct jump_actor far * far *jump_actor_groups;
extern struct jump_record far *find_jump_record(void far *records, int kind);
extern void update_actor_rest(struct jump_actor far *actor);
extern int random_below(int upper);
extern int direction_from_delta(int row_delta, int column_delta);
extern long jump_coordinates_differ(int first_row, int first_column,
                                    int second_row, int second_column);
extern void copy_jump_text(char far *destination, char far *source);
extern void append_jump_text(char far *destination, char far *source);
extern char far *jump_actor_name(struct jump_actor far *actor);
extern void select_jump_mode(int mode);
extern void display_jump_message(char far *message);
extern int calculate_jump_value(struct jump_actor far *actor, int kind,
                                int statistic);
extern struct jump_record far *create_jump_record(
    struct jump_actor far *actor, int kind, int first, int second,
    int third, int fourth);
extern void choose_jump_destination(int row, int column,
                                    int far *destination_row,
                                    int far *destination_column,
                                    int distance, int direction);
extern struct jump_record far *create_jump_secondary(
    int kind, int first, int second, int third, int fourth);
extern void attach_jump_secondary(struct jump_record far *record,
                                  struct jump_record far *secondary);
extern void apply_jump_record(struct jump_actor far *actor,
                              struct jump_record far *record);
extern int actor_minimum_value(struct jump_actor far *actor);
extern char far jump_message_buffer[];

static char jump_prefix[] = "the ";
static char jump_towards_player[] = " jumps towards you";
static char jump_suffix[] = " jumps";

int update_actor_jump(struct jump_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    struct jump_record far *record;
    struct jump_record far *secondary;
    int direction;
    register int displacement, resistance;

    /* Preserve Turbo C's original SI/DI allocation without emitted code. */
    (void)sizeof(displacement = 0);

    if ((actor->flags & 0x20) != 0)
        return 0;
    if ((actor->flags & 0x10) != 0)
        return 0;

    if (find_jump_record(actor->effects, 0x97) != 0) {
        update_actor_rest(actor);
        return 1;
    }

    if (find_jump_record(actor->effects, 0x89) != 0) {
        do {
            direction = random_below(9);
        } while (direction == 5);
    } else {
        direction = direction_from_delta(
            (int)actor->target->row - (int)actor->row,
            (int)actor->target->column - (int)actor->column);
    }

    if (jump_actor_groups[
            jump_shared.map[(unsigned)actor->row +
                            jump_shared.row_delta[direction]]
                [(unsigned)actor->column +
                 jump_shared.column_delta[direction]].actor_group] != 0 &&
        jump_actor_groups[
            jump_shared.map[(unsigned)actor->row +
                            jump_shared.row_delta[direction]]
                [(unsigned)actor->column +
                 jump_shared.column_delta[direction]].actor_group] !=
            jump_shared.current_actor)
        return 0;

    if (jump_coordinates_differ(
            jump_shared.current_actor->row,
            jump_shared.current_actor->column,
            actor->row, actor->column) != 0) {
        copy_jump_text(jump_message_buffer, jump_prefix);
        append_jump_text(jump_message_buffer, jump_actor_name(actor));
        if (actor->target == jump_shared.current_actor)
            append_jump_text(jump_message_buffer, jump_towards_player);
        else
            append_jump_text(jump_message_buffer, jump_suffix);
        select_jump_mode(6);
        display_jump_message(jump_message_buffer);
    }

    resistance = calculate_jump_value(actor, 0x406,
                                      actor->stats->strength) / 3;
    if (random_below(20) < 3)
        create_jump_record(actor, 0x97, 0, -1, 0x406, 0);

    if (random_below(100) >
        calculate_jump_value(actor, 0x41e,
                             actor->stats->resistance) * 2) {
        if (random_below(100) < 51)
            --resistance;
        else
            resistance -= 2;
    }

    if (actor->level < 20)
        displacement = resistance * 20 + 20;
    else if (actor->level < 50)
        displacement = resistance * 20;
    else if (actor->level < 100)
        displacement = resistance * 20 - 20;
    else if (actor->level < 175)
        displacement = resistance * 20 - 40;
    else if (actor->level < 250)
        displacement = resistance * 20 - 60;
    else
        displacement = 0;

    record = create_jump_record(actor, 0x0b, 0, displacement, 0, 0);
    record->flags |= 1;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    choose_jump_destination(actor->row, actor->column,
                            row_pointer, column_pointer,
                            displacement / 40, direction);
    secondary = create_jump_secondary(
        0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
    attach_jump_secondary(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    apply_jump_record(actor, record);
    actor->accumulated_value += actor_minimum_value(actor);
    return 1;
}
