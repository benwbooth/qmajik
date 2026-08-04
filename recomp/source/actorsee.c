/* Actor-to-actor line-of-sight selection recovered from MAJIK.EXE. */

extern int __abs__(int value);

struct sight_actor {
    char unused_00[0x2d];
    unsigned char flags;
    char unused_2e[2];
    unsigned char state_flags;
};

struct sight_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct sight_map_cell sight_map_row[50];

struct sight_shared_state {
    char unused_0000[0x108];
    sight_map_row far *map;
};

#ifdef QMAJIK_NATIVE_DATA_C041
#define sight_shared (*(struct sight_shared_state near *)QMAJIK_ND000_ADDRESS(0))
#else
struct sight_shared_state sight_shared;
#endif
typedef struct sight_actor far * far *sight_actor_table;
extern unsigned char actor_detach_error;
#define sight_actor_lists \
    (*(sight_actor_table *)(&actor_detach_error + 4U))
extern int evaluate_record_target();
extern int cell_transmits_sight(int row, int column);
extern int calculate_cell_value(int row, int column);

struct sight_actor far *find_visible_actor(int start_row, int start_column,
                                           int target_row, int target_column)
{
    int delta_row;
    int delta_column;
    int residual_row;
    int residual_column;
    int row_step;
    int column_step;
    int line_constant;
    int direction;
    int ignores_obstacles;
    int threshold;
    struct sight_actor far *target_actor;
    struct sight_actor far *source_actor;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    source_actor =
        sight_actor_lists[sight_shared.map[row][column].actor_list];
    if (source_actor == 0 ||
        __abs__(target_row - row) > 12 ||
        __abs__(target_column - column) > 12 ||
        (source_actor->state_flags & 0x80) != 0)
        return 0;

    if ((source_actor->flags & 8) != 0)
        ignores_obstacles = 1;
    else
        ignores_obstacles = 0;
    threshold = evaluate_record_target(source_actor);
    threshold = 100 - threshold;
    delta_row = target_row - row;
    delta_column = target_column - column;
    residual_row = __abs__(delta_row);
    residual_column = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = delta_column * row * -1 + delta_row * column;

    if (residual_row == residual_column)
        direction = 1;
    if (residual_column > residual_row)
        direction = 8;
    if (residual_row > residual_column)
        direction = 0x10;
    if (residual_row == 0)
        direction = 2;
    if (residual_column == 0)
        direction = 4;

    residual_row = delta_row;
    residual_column = delta_column;
    while (delta_row != 0 || delta_column != 0) {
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
            row = (line_constant - residual_row * column) /
                  (residual_column * -1);
            break;
        case 0x10:
            row += row_step;
            column = (residual_column * row + line_constant) /
                     residual_row;
            break;
        }

        if (ignores_obstacles == 0 &&
            cell_transmits_sight(row, column) == 0) {
            if (row != target_row || column != target_column)
                return 0;
        }
        delta_row = target_row - row;
        delta_column = target_column - column;
    }

    if (row != target_row || column != target_column)
        return 0;
    target_actor =
        sight_actor_lists[sight_shared.map[row][column].actor_list];
    if (target_actor == 0 || calculate_cell_value(row, column) < threshold)
        return 0;
    if ((target_actor->flags & 0x20) != 0) {
        if ((source_actor->flags & 0x40) == 0)
            goto actor_not_visible;
    }
    return target_actor;

actor_not_visible:
    return 0;
}
