#include "gstate.h"
/* Square record-list and floor-list attachment recovered from MAJIK.EXE. */

/* Pool-record view of a chain member; the row/column bytes are only
   stamped on the floor-item path. */
struct cell_node {
    struct cell_node far *next;         /* +0x00 chain link */
    struct cell_node far *previous;     /* +0x04 backward link */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
};

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
struct cell_square {
    int floor_list;                     /* +0x00 floor-list table index */
    int creature;                       /* +0x02 creature-list table index */
    int record_list;                    /* +0x04 record-list table index */
    int terrain;                        /* +0x06 the position's kind word */
};

struct cell_row {
    struct cell_square cells[50];
};

/* Screen/terrain grid cell: glyph plus change/seen bits. */
struct mark_cell {
    unsigned char glyph;
    unsigned char flags;                /* bit 1 marks the square changed */
};

struct mark_row {
    struct mark_cell cells[50];
};

extern unsigned char nd001a;
/* The 100x50 grid pointer at DGROUP+0x108 (flat 0x4_0678). */
#define grid_cells \
    (*(struct cell_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
/* The screen/terrain grid pointer at DGROUP+0x13b (flat 0x4_06AB). */
#define map_marks \
    (*(struct mark_row far * far *)(QMAJIK_GAME_DATA_BASE + 315U))
#ifdef QMAJIK_NATIVE_DATA_CELL
/* Record-list table 0x4_0AD2 and floor-list table 0x4_0ACA (catalog 9). */
#define cell_node_groups (*(struct cell_node far * far * near *)((unsigned char near *)&nd002 + 18))
#define cell_object_groups (*(struct cell_node far * far * near *)((unsigned char near *)&nd002 + 10))
#else
struct cell_node far * far *cell_node_groups;
struct cell_node far * far *cell_object_groups;
#endif
/* Far pointers to the table-full messages, stored in nd001a's data. */
#define cell_group_error_message \
    (*(char far * far *)(&nd001a + 34U))
#define cell_object_group_error_message \
    (*(char far * far *)(&nd001a + 38U))

int report_cell_group_failure(char far *message);
int visit_chained_owner_actions(void far *chain, int flags);

/* Attach a record chain to a square's record list: reuse the square's
   slot when it has one, prepending the chain, else probe the table
   for a free slot (1..997 — the last two are unreachable by design),
   and mark the screen cell changed. */
int add_node_chain_to_cell(int source_row, int column,
                           struct cell_node far *chain)
{
    register int row;
    register int group;
    struct cell_node far *old_head;

    row = source_row;
    if (grid_cells[row].cells[column].record_list == 0) {
        group = 1;
        while (cell_node_groups[group] != 0 && group < 999)
            ++group;
        if (group < 998) {
            grid_cells[row].cells[column].record_list = group;
            cell_node_groups[group] = chain;
        } else {
            report_cell_group_failure(cell_group_error_message);
        }
    } else {
        old_head = cell_node_groups[
            grid_cells[row].cells[column].record_list];
        cell_node_groups[grid_cells[row].cells[column].record_list] = chain;
        while (chain->next != 0)
            chain = chain->next;
        chain->next = old_head;
        old_head->previous = chain;
    }
    map_marks[row].cells[column].flags |= 1;
    return 0;
}

/* Attach an item chain to a square's floor list: mark the screen cell
   changed, stamp every item's row/column, prepend to the square's
   slot or probe the floor table for a free one (1..298), then run the
   chain's arrival actions (tag 0x3f0). */
int add_object_chain_to_cell(int row, int column,
                             struct cell_node far *chain)
{
    register int group;
    struct cell_node far *cursor;
    struct cell_node far *old_head;

    if (chain != 0) {
        map_marks[row].cells[column].flags |= 1;
        if (grid_cells[row].cells[column].floor_list == 0) {
            group = 1;
            while (cell_object_groups[group] != 0 && group < 299)
                ++group;
            if (group < 299) {
                grid_cells[row].cells[column].floor_list = group;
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
                grid_cells[row].cells[column].floor_list];
            cell_object_groups[grid_cells[row].cells[column].floor_list] =
                chain;
            cursor->next = old_head;
            old_head->previous = cursor;
        }
        visit_chained_owner_actions(chain, 0x3f0);
    }
    return 0;
}
