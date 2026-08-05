#include "maptypes.h"
/* Creature-to-creature line-of-sight check recovered from MAJIK.EXE (CREATURE_IN_VIEW, MAJIK+0x5071). */

extern int __abs__(int operand);

/* Creature record, 49 bytes (recomp/NAMING.md). The walk reads the
   state-flag bits (8 sees through walls, 0x20 hidden, 0x40 sees the
   unseeable, 0x80 no longer there) and the modes byte (0x80 cannot
   see). */
struct sight_actor {
    struct sight_actor far *next;
    struct sight_actor far *previous;
    void far *effects;               /* +0x08: its own effect chain */
    unsigned int flags_word;         /* +0x0c: generic record flags */
    unsigned int tag;                /* +0x0e */
    struct sight_actor far *quarry;  /* +0x10: what it has fixed on */
    void far *stats;                 /* +0x14: 28-byte stats block */
    int cleared_on_reuse[QMAJIK_ALLOCATOR_CLEARED_WORDS];         /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                 /* +0x1c: sixteen equipment-slot pointers */
    void far *pending_action;        /* +0x20: record run in place of a turn */
    int stored_moves;                /* +0x24: the tick this creature acts on */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28: half-plus-ten is its hearing radius */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b */
    unsigned char column;            /* +0x2c */
    unsigned char state_flags;       /* +0x2d */
    unsigned char glyph;             /* +0x2e */
    unsigned char temperament;       /* +0x2f */
    unsigned char modes;             /* +0x30: 0x80 = cannot see */
};

/* One 8-byte grid entry: three list-table indexes and the terrain word. */
typedef qmajik_index_cell sight_map_row[QMAJIK_MAP_COLUMNS];

/* Partial view of the game-state block at flat 0x40570 (recomp/NAMING.md);
   only the grid pointer at +0x108 is read here. */
struct sight_shared_state {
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
    sight_map_row far *grid;           /* 0x40678: the 100x50 grid */
};

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define sight_shared (*(struct sight_shared_state near *)QMAJIK_GAME_DATA_ADDRESS(0))
#else
struct sight_shared_state sight_shared;
#endif
typedef struct sight_actor far * far *sight_actor_table;
extern unsigned char floor_list_table;
/* The creature-list table at image 0x40ACE, one far pointer a slot. */
#define sight_actor_lists \
    (*(sight_actor_table *)(&floor_list_table + 4U))
extern int effective_seeing();          /* concealment/stealth score */
extern int cell_transmits_sight(int row, int column);
extern int noticing_roll(int row, int column);  /* noticing roll */

/* CREATURE_IN_VIEW (MAJIK+0x5071): can the creature standing at
   (start_row, start_column) see the one at (target_row, target_column)?
   Both squares must lie within twelve of each other, every square walked
   along the line must transmit sight (unless the viewer sees through
   walls), and the noticing roll at the target must beat 100 minus the
   viewer's concealment score. Hidden targets (0x20) need a viewer that
   sees the unseeable (0x40). Returns the seen creature, or null. */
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
    int line_shape;   /* 1 diagonal, 2 one row, 4 one column, 8 column-major, 0x10 row-major */
    int ignores_obstacles;
    int threshold;
    struct sight_actor far *target_actor;
    struct sight_actor far *source_actor;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    source_actor =
        sight_actor_lists[sight_shared.grid[row][column].creature];
    if (source_actor == 0 ||
        __abs__(target_row - row) > QMAJIK_SIGHT_MAXIMUM_AXIS_DISTANCE ||
        __abs__(target_column - column) >
            QMAJIK_SIGHT_MAXIMUM_AXIS_DISTANCE ||
        (source_actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0)
        return 0;

    if ((source_actor->state_flags &
         QMAJIK_CREATURE_SEES_THROUGH_WALLS) != 0)
        ignores_obstacles = 1;
    else
        ignores_obstacles = 0;
    threshold = effective_seeing(source_actor);
    threshold = QMAJIK_PERCENT_SCALE - threshold;
    delta_row = target_row - row;
    delta_column = target_column - column;
    residual_row = __abs__(delta_row);
    residual_column = __abs__(delta_column);
    row_step = delta_row > 0 ? 1 : -1;
    column_step = delta_column > 0 ? 1 : -1;
    line_constant = delta_column * row * -1 + delta_row * column;

    if (residual_row == residual_column)
        line_shape = QMAJIK_LINE_DIAGONAL;
    if (residual_column > residual_row)
        line_shape = QMAJIK_LINE_COLUMN_MAJOR;
    if (residual_row > residual_column)
        line_shape = QMAJIK_LINE_ROW_MAJOR;
    if (residual_row == 0)
        line_shape = QMAJIK_LINE_VERTICAL;
    if (residual_column == 0)
        line_shape = QMAJIK_LINE_HORIZONTAL;

    residual_row = delta_row;
    residual_column = delta_column;
    while (delta_row != 0 || delta_column != 0) {
        switch (line_shape) {
        case QMAJIK_LINE_DIAGONAL:
            row += row_step;
        case QMAJIK_LINE_VERTICAL:
            column += column_step;
            break;
        case QMAJIK_LINE_HORIZONTAL:
            row += row_step;
            break;
        case QMAJIK_LINE_COLUMN_MAJOR:
            column += column_step;
            row = (line_constant - residual_row * column) /
                  (residual_column * -1);
            break;
        case QMAJIK_LINE_ROW_MAJOR:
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
        sight_actor_lists[sight_shared.grid[row][column].creature];
    if (target_actor == 0 || noticing_roll(row, column) < threshold)
        return 0;
    if ((target_actor->state_flags & QMAJIK_CREATURE_HIDDEN) != 0) {
        if ((source_actor->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) == 0)
            goto actor_not_visible;
    }
    return target_actor;

actor_not_visible:
    return 0;
}
