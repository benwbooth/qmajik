#include "qconst.h"
/* Obstacle-aware line-of-sight walk recovered from MAJIK.EXE (CAN_SEE, MAJIK+0x52F8). */

extern int __abs__(int operand);

/* Creature record, 49 bytes (recomp/NAMING.md). The walk reads the
   state-flag bit 8 (sees through walls) and the modes bit 0x80 (cannot
   see). */
struct path_actor {
    struct path_actor far *next;
    struct path_actor far *previous;
    void far *effects;               /* +0x08: its own effect chain */
    unsigned int flags_word;         /* +0x0c: generic record flags */
    unsigned int tag;                /* +0x0e */
    void far *quarry;                /* +0x10: what it has fixed on */
    void far *stats;                 /* +0x14: 28-byte stats block */
    int cleared_on_reuse[QMAJIK_ALLOCATOR_CLEARED_WORDS];         /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                 /* +0x1c: sixteen equipment-slot pointers */
    void far *pending_action;        /* +0x20: record run in place of a turn */
    int stored_moves;                /* +0x24: the tick this creature acts on */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28 */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b */
    unsigned char column;            /* +0x2c */
    unsigned char state_flags;       /* +0x2d: bit 8 = sees through walls */
    unsigned char glyph;             /* +0x2e */
    unsigned char temperament;       /* +0x2f */
    unsigned char modes;             /* +0x30: 0x80 = cannot see */
};

/* Floor record view: the chain of records hanging beneath it at +0x14
   is what the walk searches for sight-blocking effects. */
struct path_node {
    struct path_node far *next;
    struct path_node far *previous;
    unsigned int kind;               /* +0x08 */
    unsigned int handler;            /* +0x0a */
    unsigned int flags;              /* +0x0c */
    unsigned int tag;                /* +0x0e */
    unsigned int strength;           /* +0x10 */
    unsigned int magnitude;          /* +0x12 */
    void far *contents;              /* +0x14: records hanging beneath it */
};

/* One 8-byte grid entry: three list-table indexes and the terrain word
   (3 doorway/uncarved, 8 wall/carved block sight). */
struct path_cell {
    unsigned int floor_list;
    unsigned int creature_list;
    unsigned int record_list;
    int terrain;
};

typedef struct path_cell path_row[QMAJIK_MAP_COLUMNS];

/* Partial view of the game-state block at flat 0x40570 (recomp/NAMING.md);
   only the grid pointer at +0x108 is read here. */
struct path_shared_state {
    unsigned char data_group_head[10]; /* 0x40570: bytes ahead of the first C object */
    int chosen_rubble_glyph;           /* 0x4057A */
    int view_columns;                  /* 0x4057C: columns the view shows (16) */
    int view_rows;                     /* 0x4057E: rows the view shows (24) */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];              /* 0x40580: per-direction column steps */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                 /* 0x40594: per-direction row steps */
    char direction_pairs[QMAJIK_DIRECTION_PAIR_BYTES];          /* 0x405A8: rest of movement_and_startup_data's direction words */
    unsigned char glyph_text;          /* 0x405D0: one-character glyph draw string */
    char help_and_messages[0x9f];      /* 0x405D1: help-entry pointers and strings */
    void far *run_image;               /* 0x40670 */
    void far *region_buffer;           /* 0x40674 */
    path_row far *grid;                /* 0x40678: the 100x50 grid */
};

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define path_shared (*(struct path_shared_state near *)QMAJIK_GAME_DATA_ADDRESS(0))
#else
struct path_shared_state path_shared;
#endif
typedef struct path_node far * far *path_floor_table;
typedef void far * far *path_record_table;
extern unsigned char floor_list_table;
/* The floor-list table at image 0x40ACA, one far pointer a slot. */
#define path_object_lists \
    (*(path_floor_table *)&floor_list_table)
/* The record-list table at image 0x40AD2. */
#define path_field_lists \
    (*(path_record_table *)(&floor_list_table + 8U))
extern int position_in_bounds(int row, int column);
extern int effective_seeing();          /* concealment/stealth score */
extern int noticing_roll(int row, int column);  /* noticing roll */
extern void far *find_record_by_kind();

/* CAN_SEE (MAJIK+0x52F8): can the creature see the coordinate? The
   target must lie within twelve squares and pass the noticing roll
   against 100 minus the creature's concealment score, and every square
   walked along the line must be free of sight-stopping records (kind
   0x45c, unless a see-through record 0x55 lies with it) and of blocking
   terrain (3 doorway, 8 wall) -- all waived when the creature sees
   through walls, except plain walls. */
int can_see_coordinate(struct path_actor far *actor,
                            int target_row, int target_column)
{
    int terrain_kind;
    int ignores_obstacles;
    int threshold;
    int remaining_row;
    int remaining_column;
    int row_delta;
    int column_delta;
    int row_step;
    int column_step;
    int line_constant;
    int line_shape;   /* 1 diagonal, 2 one row, 4 one column, 8 column-major, 0x10 row-major */
    void far *square_records;
    struct path_node far *floor_record;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (position_in_bounds(row, column) == 0 ||
        __abs__(target_row - row) > 12 ||
        __abs__(target_column - column) > 12 ||
        (actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0)
        return 0;

    threshold = effective_seeing(actor);
    threshold = 100 - threshold;
    if (noticing_roll(target_row, target_column) < threshold)
        return 0;
    if ((actor->state_flags & 8) != 0)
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
        line_shape = 1;
    if (column_delta > row_delta)
        line_shape = 8;
    if (row_delta > column_delta)
        line_shape = 0x10;
    if (row_delta == 0)
        line_shape = 2;
    if (column_delta == 0)
        line_shape = 4;

    row_delta = remaining_row;
    column_delta = remaining_column;
    while (remaining_row != 0 || remaining_column != 0) {
        switch (line_shape) {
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

        square_records =
            path_field_lists[path_shared.grid[row][column].record_list];
        if (find_record_by_kind(square_records, QMAJIK_EFFECT_BLOCKS_CELL) != 0 &&
            ignores_obstacles == 0)
            goto path_blocked;

        floor_record =
            path_object_lists[path_shared.grid[row][column].floor_list];
        while (floor_record != 0) {
            if (find_record_by_kind(floor_record->contents, QMAJIK_EFFECT_BLOCKS_CELL) != 0 &&
                find_record_by_kind(floor_record->contents, 0x55) == 0 &&
                ignores_obstacles == 0)
                goto path_blocked;
            floor_record = floor_record->next;
        }

        terrain_kind = path_shared.grid[row][column].terrain;
        if ((terrain_kind == 3 && ignores_obstacles == 0) || terrain_kind == 8)
            goto path_blocked;
        continue;

path_blocked:
        if (remaining_row != 0 || remaining_column != 0)
            return 0;
        return 1;
    }
    return 1;
}
