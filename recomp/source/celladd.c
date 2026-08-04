#include "gstate.h"
struct cell_node {
    struct cell_node far *next;
    struct cell_node far *previous;
    char unused[5];
    unsigned char row;
    unsigned char column;
};

struct cell_record {
    int object_group;
    char unused[2];
    int node_group;
    char rest[2];
};

struct cell_row {
    struct cell_record cells[50];
};

struct mark_cell {
    unsigned char value;
    unsigned char flags;
};

struct mark_row {
    struct mark_cell cells[50];
};

extern unsigned char nd001a;
#define grid_cells \
    (*(struct cell_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define map_marks \
    (*(struct mark_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#ifdef QMAJIK_NATIVE_DATA_CELL
#define cell_node_groups (*(struct cell_node far * far * near *)((unsigned char near *)&nd002 + 18))
#define cell_object_groups (*(struct cell_node far * far * near *)((unsigned char near *)&nd002 + 10))
#else
struct cell_node far * far *cell_node_groups;
struct cell_node far * far *cell_object_groups;
#endif
#define cell_group_error_message \
    (*(char far * far *)(&nd001a + 34U))
#define cell_object_group_error_message \
    (*(char far * far *)(&nd001a + 38U))

int report_cell_group_failure(char far *message);
int visit_chained_owner_actions(void far *chain, int flags);

int add_node_chain_to_cell(int source_row, int column,
                           struct cell_node far *chain)
{
    register int row;
    register int group;
    struct cell_node far *old_head;

    row = source_row;
    if (grid_cells[row].cells[column].node_group == 0) {
        group = 1;
        while (cell_node_groups[group] != 0 && group < 999)
            ++group;
        if (group < 998) {
            grid_cells[row].cells[column].node_group = group;
            cell_node_groups[group] = chain;
        } else {
            report_cell_group_failure(cell_group_error_message);
        }
    } else {
        old_head = cell_node_groups[
            grid_cells[row].cells[column].node_group];
        cell_node_groups[grid_cells[row].cells[column].node_group] = chain;
        while (chain->next != 0)
            chain = chain->next;
        chain->next = old_head;
        old_head->previous = chain;
    }
    map_marks[row].cells[column].flags |= 1;
    return 0;
}

int add_object_chain_to_cell(int row, int column,
                             struct cell_node far *chain)
{
    register int group;
    struct cell_node far *cursor;
    struct cell_node far *old_head;

    if (chain != 0) {
        map_marks[row].cells[column].flags |= 1;
        if (grid_cells[row].cells[column].object_group == 0) {
            group = 1;
            while (cell_object_groups[group] != 0 && group < 299)
                ++group;
            if (group < 299) {
                grid_cells[row].cells[column].object_group = group;
                cell_object_groups[group] = chain;
                cursor = chain;
                while (cursor != 0) {
                    cursor->row = (unsigned char)row;
                    cursor->column = (unsigned char)column;
                    cursor = cursor->next;
                }
            } else {
                report_cell_group_failure(cell_object_group_error_message);
            }
        } else {
            chain->row = (unsigned char)row;
            chain->column = (unsigned char)column;
            cursor = chain;
            while (cursor->next != 0) {
                cursor = cursor->next;
                cursor->row = (unsigned char)row;
                cursor->column = (unsigned char)column;
            }
            old_head = cell_object_groups[
                grid_cells[row].cells[column].object_group];
            cell_object_groups[grid_cells[row].cells[column].object_group] =
                chain;
            cursor->next = old_head;
            old_head->previous = cursor;
        }
        visit_chained_owner_actions(chain, 0x3f0);
    }
    return 0;
}
