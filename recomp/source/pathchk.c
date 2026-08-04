/* Obstacle-aware actor-to-coordinate path check recovered from MAJIK.EXE. */

extern int __abs__(int value);

struct path_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct path_node {
    struct path_node far *next;
    char unused_04[0x10];
    void far *records;
};

struct path_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    int kind;
};

typedef struct path_cell path_row[50];

struct path_shared_state {
    char unused_0000[0x108];
    path_row far *map;
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define path_shared (*(struct path_shared_state near *)QMAJIK_ND000_ADDRESS(0))
#else
struct path_shared_state path_shared;
#endif
typedef struct path_node far * far *path_object_table;
typedef void far * far *path_field_table;
extern unsigned char actor_detach_error;
#define path_object_lists \
    (*(path_object_table *)&actor_detach_error)
#define path_field_lists \
    (*(path_field_table *)(&actor_detach_error + 8U))
extern int position_in_bounds(int row, int column);
extern int evaluate_record_target();
extern int calculate_cell_value(int row, int column);
extern void far *find_record_by_key_8();

int path_reaches_coordinate(struct path_actor far *actor,
                            int target_row, int target_column)
{
    int cell_kind;
    int ignores_obstacles;
    int threshold;
    int remaining_row;
    int remaining_column;
    int row_delta;
    int column_delta;
    int row_step;
    int column_step;
    int line_constant;
    int direction;
    void far *field;
    struct path_node far *node;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (position_in_bounds(row, column) == 0 ||
        __abs__(target_row - row) > 12 ||
        __abs__(target_column - column) > 12 ||
        (actor->state_flags & 0x80) != 0)
        return 0;

    threshold = evaluate_record_target(actor);
    threshold = 100 - threshold;
    if (calculate_cell_value(target_row, target_column) < threshold)
        return 0;
    if ((actor->flags & 8) != 0)
        ignores_obstacles = 1;
    else
        ignores_obstacles = 0;

    remaining_row = target_row - row;
    remaining_column = target_column - column;
    row_delta = __abs__(remaining_row);
    column_delta = __abs__(remaining_column);
    row_step = remaining_row > 0 ? 1 : -1;
    column_step = remaining_column > 0 ? 1 : -1;
    line_constant = remaining_column * row * -1 +
                    remaining_row * column;

    if (row_delta == column_delta)
        direction = 1;
    if (column_delta > row_delta)
        direction = 8;
    if (row_delta > column_delta)
        direction = 0x10;
    if (row_delta == 0)
        direction = 2;
    if (column_delta == 0)
        direction = 4;

    row_delta = remaining_row;
    column_delta = remaining_column;
    while (remaining_row != 0 || remaining_column != 0) {
        switch (direction) {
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
            row = (line_constant - row_delta * column) /
                  (column_delta * -1);
            break;
        case 0x10:
            row += row_step;
            column = (column_delta * row + line_constant) / row_delta;
            break;
        }

        remaining_row = target_row - row;
        remaining_column = target_column - column;

        field = path_field_lists[path_shared.map[row][column].field_list];
        if (find_record_by_key_8(field, 0x45c) != 0 &&
            ignores_obstacles == 0)
            goto path_blocked;

        node = path_object_lists[path_shared.map[row][column].object_list];
        while (node != 0) {
            if (find_record_by_key_8(node->records, 0x45c) != 0 &&
                find_record_by_key_8(node->records, 0x55) == 0 &&
                ignores_obstacles == 0)
                goto path_blocked;
            node = node->next;
        }

        cell_kind = path_shared.map[row][column].kind;
        if ((cell_kind == 3 && ignores_obstacles == 0) || cell_kind == 8)
            goto path_blocked;
        continue;

path_blocked:
        if (remaining_row != 0 || remaining_column != 0)
            return 0;
        return 1;
    }
    return 1;
}
