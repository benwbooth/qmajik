#include "qapi.h"
#include "actors.h"
#include "maptypes.h"
#include "gstate.h"
/* Creature-to-creature line-of-sight check recovered from MAJIK.EXE (CREATURE_IN_VIEW, MAJIK+0x5071). */

#ifndef __clang__
extern int __abs__(int operand);
#endif

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define sight_grid \
    (*(qmajik_index_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GRID_POINTER_OFFSET))
#else
#define sight_grid ((qmajik_index_row far *)shared_game_state.grid)
#endif
typedef qmajik_actor far * far *sight_actor_table;
extern unsigned char floor_list_table;
/* The creature-list table at image 0x40ACE, one far pointer a slot. */
#define sight_actor_lists \
    (*(sight_actor_table *)(&floor_list_table + 4U))
#ifndef __clang__
extern int effective_seeing();          /* concealment/stealth score */
#endif
#ifndef __clang__
extern int cell_transmits_sight(int row, int column);
#endif
#ifndef __clang__
extern int noticing_roll(int row, int column);  /* noticing roll */
#endif

/* CREATURE_IN_VIEW (MAJIK+0x5071): can the creature standing at
   (start_row, start_column) see the one at (target_row, target_column)?
   Both squares must lie within twelve of each other, every square walked
   along the line must transmit sight (unless the viewer sees through
   walls), and the noticing roll at the target must beat 100 minus the
   viewer's concealment score. Hidden targets (0x20) need a viewer that
   sees the unseeable (0x40). Returns the seen creature, or null. */
qmajik_actor far *find_visible_actor(int start_row, int start_column,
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
    qmajik_actor far *target_actor;
    qmajik_actor far *source_actor;
    register int row;
    register int column;

    column = start_column;
    row = start_row;
    source_actor =
        sight_actor_lists[sight_grid[row][column].creature];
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
        sight_actor_lists[sight_grid[row][column].creature];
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
