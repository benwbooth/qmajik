#include "gstate.h"
struct grid_cell {
    char unused[4];
    int list_index;
    int kind;
};

struct grid_row {
    struct grid_cell cells[50];
};

struct item_node {
    struct item_node far *next;
    char unused[4];
    int kind;
    char unused_10[8];
    int value;
};

extern struct grid_row far *grid_cells;
extern int far direction_columns[];
extern int far direction_rows[];

struct direction_link {
    int next;
    int unused;
};

extern struct direction_link far direction_links[];

extern unsigned char actor_detach_error;
#define grid_cells \
    (*(struct grid_row far * near *)(QMAJIK_GAME_DATA_BASE + 264U))
#define direction_columns ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_rows ((int far *)(QMAJIK_GAME_DATA_BASE + 36U))
#define direction_links \
    ((struct direction_link far *)(QMAJIK_GAME_DATA_BASE + 56U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x1de8
int count_adjacent_kind_two(int row, int column)
{
    register int direction;
    register int count;
    int index;

    if (grid_cells[row].cells[column].kind != 2)
        return 0;
    direction = 1;
    count = 0;
    for (index = 1; index < 9; ++index) {
        if (grid_cells[direction_rows[direction] + row]
                .cells[direction_columns[direction] + column].kind == 2)
            ++count;
        direction = direction_links[direction].next;
    }
    return count;
}

int has_four_kind_transitions(int row, int column)
{
    register int direction;
    register int count;
    int index;
    int second_kind;
    int first_kind;

    if (grid_cells[row].cells[column].kind == 2) {
        direction = 1;
        count = 0;
        for (index = 1; index < 9; ++index) {
            first_kind = grid_cells[direction_rows[direction] + row]
                             .cells[direction_columns[direction] + column].kind;
            second_kind =
                grid_cells[direction_rows[direction_links[direction].next] + row]
                    .cells[direction_columns[direction_links[direction].next] +
                           column].kind;
            if (first_kind == 2 &&
                (second_kind == 3 || second_kind == 8))
                ++count;
            if (second_kind == 2 &&
                (first_kind == 3 || first_kind == 8))
                ++count;
            direction = direction_links[direction].next;
        }
        if (count == 4)
            return 1;
    }
    return 0;
}
#endif

extern struct item_node far * far *item_groups;
extern int far current_level;
#define item_groups \
    (*(struct item_node far * far * near *)(&actor_detach_error + 8U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
int calculate_cell_value(int row, int column)
{
    struct item_node far *node;
    register int value;

    node = item_groups[grid_cells[row].cells[column].list_index];
    value = 0;
    while (node != 0) {
        if (node->kind == 0x25) {
            value += node->value;
            break;
        }
        node = node->next;
    }
    if (current_level < 7)
        value += 100;
    else if (current_level < 12)
        value += 75;
    else if (current_level < 17)
        value += 50;
    else
        value += 25;
    return value;
}
#endif
