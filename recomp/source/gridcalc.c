#include "gstate.h"
/* Grid-neighbourhood counts and the noticing roll recovered from MAJIK.EXE. */

/* Eight-byte grid entry (catalog 9). */
struct grid_cell {
    unsigned int floor_list;   /* +0x00 slot in the floor-list table (0x40ACA) */
    unsigned int creature;     /* +0x02 slot in the creature-list table (0x40ACE) */
    int record_list;           /* +0x04 slot in the record-list table (0x40AD2) */
    int terrain;               /* +0x06 the square's kind word (2/3/6/8) */
};

struct grid_row {
    struct grid_cell cells[50];
};

/* Pool-record header view (catalog 1); a record on a square's list. */
struct item_node {
    struct item_node far *next;      /* +0x00 chain link */
    struct item_node far *previous;  /* +0x04 backward link */
    int kind;                        /* +0x08 record kind; 0x25 = light */
    int handler;                     /* +0x0a handler-table index (0x4E121) */
    int flags;                       /* +0x0c flags word */
    int tag;                         /* +0x0e second identifier */
    int strength;                    /* +0x10 strength word */
    int magnitude;                   /* +0x12 magnitude word */
};

extern struct grid_row far *grid_cells;
extern int far direction_columns[];
extern int far direction_rows[];

/* One entry of the direction ring at DGROUP+0x38: the next direction to
   visit, then a word no recovered reader touches. */
struct direction_link {
    int next;
    int spare_word;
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
/* Count the neighbours of a kind-2 square whose own kind word is 2,
   walking the eight directions in ring order. */
int count_adjacent_kind_two(int row, int column)
{
    register int direction;
    register int count;
    int index;

    if (grid_cells[row].cells[column].terrain != 2)
        return 0;
    direction = 1;
    count = 0;
    for (index = 1; index < 9; ++index) {
        if (grid_cells[direction_rows[direction] + row]
                .cells[direction_columns[direction] + column].terrain == 2)
            ++count;
        direction = direction_links[direction].next;
    }
    return count;
}

/* True when walking the ring around a kind-2 square crosses between
   kind 2 and kind 3-or-8 exactly four times. */
int has_four_kind_transitions(int row, int column)
{
    register int direction;
    register int count;
    int index;
    int second_kind;
    int first_kind;

    if (grid_cells[row].cells[column].terrain == 2) {
        direction = 1;
        count = 0;
        for (index = 1; index < 9; ++index) {
            first_kind = grid_cells[direction_rows[direction] + row]
                             .cells[direction_columns[direction] + column].terrain;
            second_kind =
                grid_cells[direction_rows[direction_links[direction].next] + row]
                    .cells[direction_columns[direction_links[direction].next] +
                           column].terrain;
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
/* The record-list table pointer at 0x40AD2 (actor_detach_error + 8). */
#define item_groups \
    (*(struct item_node far * far * near *)(&actor_detach_error + 8U))
/* Dungeon level at DGROUP+0x120 (0x40690). */
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x21b3
/* The noticing roll (image 0x23760, catalog 17 NOTICING_ROLL): the
   magnitude of a kind-0x25 (light) record on the square's record list,
   plus a base that falls with depth (100/75/50/25 at levels
   <7/<12/<17/deeper). */
int calculate_cell_value(int row, int column)
{
    struct item_node far *node;
    register int value;

    node = item_groups[grid_cells[row].cells[column].record_list];
    value = 0;
    while (node != 0) {
        if (node->kind == 0x25) {
            value += node->magnitude;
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
