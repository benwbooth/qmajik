#include "gstate.h"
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

#define move_shared \
    (*(struct move_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char actor_detach_error;
#define move_object_lists \
    (*(struct movable_record far * far * far *)&actor_detach_error)
extern struct movable_record far *find_random_nearby_object(
    unsigned far *row, unsigned far *column);
extern int detach_object_chain();
extern int write_message_line();
extern int resolve_record_position();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int create_move_effect(struct move_actor far *actor,
                              struct movable_record far *record,
                              int row, int column);
extern int move_actor_minimum_value(struct move_actor far *actor);
#endif

static char message_what_object[] = "what object?";
static char message_aborted[] = "aborted";
static char message_no_object[] = "no object there";
char message_move_where[] = "move where?";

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
        detach_object_chain(record);
        record->row = row;
        record->column = column;
        create_move_effect(move_shared.current_actor, record,
                           move_shared.current_actor->linked_actor->row,
                           move_shared.current_actor->linked_actor->column);
        move_shared.current_actor->accumulated_action +=
            move_actor_minimum_value(move_shared.current_actor);
        goto command_succeeded;
    }

    write_message_line(message_what_object);
    *row_pointer = move_shared.current_actor->row;
    *column_pointer = move_shared.current_actor->column;
    if (resolve_record_position(move_shared.current_actor,
                              row_pointer, column_pointer) == 0)
        goto command_aborted;

    record = move_object_lists[move_shared.map[*row_pointer][*column_pointer]
                                   .object_list];
    if (record == 0) {
        write_message_line(message_no_object);
        goto command_succeeded;
    }

    old_row = *row_pointer;
    old_column = *column_pointer;
    write_message_line(message_move_where);
    if (resolve_record_position(move_shared.current_actor,
                              row_pointer, column_pointer) == 0) {
command_aborted:
        write_message_line(message_aborted);
        return 0;
    }

    detach_object_chain(record);
    record->row = old_row;
    record->column = old_column;
    create_move_effect(move_shared.current_actor, record,
                       *row_pointer, *column_pointer);

command_succeeded:
    return 1;
}
