/* Object selection and movement command recovered from MAJIK.EXE. */

struct move_actor {
    char unused_00[0x10];
    struct move_actor far *linked_actor;
    char unused_14[0x10];
    int accumulated_action;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct movable_record {
    char unused_00[0x0c];
    unsigned char divisor;
    unsigned char row;
    unsigned char column;
};

struct move_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct move_map_cell move_map_row[50];

struct move_shared_state {
    char unused_0000[0x108];
    move_map_row far *map;
    char unused_010c[0x29];
    struct move_actor far *current_actor;
    char unused_0139[0x0a];
    struct move_actor far *selected_actor;
};

extern struct move_shared_state move_shared;
extern struct movable_record far * far *move_object_lists;
extern struct movable_record far *find_random_nearby_object(
    unsigned far *row, unsigned far *column);
extern void remove_movable_record(struct movable_record far *record);
extern void write_move_message(char far *message);
extern int resolve_move_position(struct move_actor far *actor,
                                 unsigned far *row,
                                 unsigned far *column);
extern int create_move_effect(struct move_actor far *actor,
                              struct movable_record far *record,
                              int row, int column);
extern int move_actor_minimum_value(struct move_actor far *actor);

static char message_what_object[] = "what object?";
static char message_aborted[] = "aborted";
static char message_no_object[] = "no object there";
static char message_move_where[] = "move where?";

int move_selected_object(void)
{
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    unsigned row;
    unsigned column;
    unsigned old_row;
    unsigned old_column;
    struct movable_record far *record;

    row_pointer = &row;
    column_pointer = &column;

    if (move_shared.current_actor != move_shared.selected_actor) {
        if (move_shared.current_actor->linked_actor == 0)
            return 0;
        *row_pointer = move_shared.current_actor->linked_actor->row;
        *column_pointer = move_shared.current_actor->linked_actor->column;
        record = find_random_nearby_object(row_pointer, column_pointer);
        if (record == 0)
            return 0;
        row = record->row;
        column = record->column;
        remove_movable_record(record);
        record->row = row;
        record->column = column;
        create_move_effect(move_shared.current_actor, record,
                           move_shared.current_actor->linked_actor->row,
                           move_shared.current_actor->linked_actor->column);
        move_shared.current_actor->accumulated_action +=
            move_actor_minimum_value(move_shared.current_actor);
        goto command_succeeded;
    }

    write_move_message(message_what_object);
    *row_pointer = move_shared.current_actor->row;
    *column_pointer = move_shared.current_actor->column;
    if (resolve_move_position(move_shared.current_actor,
                              row_pointer, column_pointer) == 0)
        goto command_aborted;

    record = move_object_lists[move_shared.map[*row_pointer][*column_pointer]
                                   .object_list];
    if (record == 0) {
        write_move_message(message_no_object);
        goto command_succeeded;
    }

    old_row = *row_pointer;
    old_column = *column_pointer;
    write_move_message(message_move_where);
    if (resolve_move_position(move_shared.current_actor,
                              row_pointer, column_pointer) == 0) {
command_aborted:
        write_move_message(message_aborted);
        return 0;
    }

    remove_movable_record(record);
    record->row = old_row;
    record->column = old_column;
    create_move_effect(move_shared.current_actor, record,
                       *row_pointer, *column_pointer);

command_succeeded:
    return 1;
}
