#include "qapi.h"
#include "maptypes.h"
#include "records.h"
#include "actors.h"
#include "gstate.h"
/* Obstacle-aware line-of-sight walk recovered from MAJIK.EXE (CAN_SEE, MAJIK+0x52F8). */

#ifndef __clang__
extern int __abs__(int operand);
#endif

/* Creature record, 49 bytes (recomp/NAMING.md). The walk reads the
   state-flag bit 8 (sees through walls) and the modes bit 0x80 (cannot
   see). */
typedef qmajik_actor path_actor;

/* Floor record view: the chain of records hanging beneath it at +0x14
   is what the walk searches for sight-blocking effects. */
typedef qmajik_pool_record path_node;

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define path_grid \
    (*(qmajik_index_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_GRID_POINTER_OFFSET))
#else
#define path_grid ((qmajik_index_row far *)shared_game_state.grid)
#endif
typedef path_node far * far *path_floor_table;
typedef void far * far *path_record_table;
extern unsigned char floor_list_table;
/* The floor-list table at image 0x40ACA, one far pointer a slot. */
#define path_object_lists \
    (*(path_floor_table *)&floor_list_table)
/* The record-list table at image 0x40AD2. */
#define path_field_lists \
    (*(path_record_table *)(&floor_list_table + 8U))
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif
#ifndef __clang__
extern int effective_seeing();          /* concealment/stealth score */
#endif
#ifndef __clang__
extern int noticing_roll(int row, int column);  /* noticing roll */
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif

/* CAN_SEE (MAJIK+0x52F8): can the creature see the coordinate? The
   target must lie within twelve squares and pass the noticing roll
   against 100 minus the creature's concealment score, and every square
   walked along the line must be free of sight-stopping records (kind
   0x45c, unless a see-through record 0x55 lies with it) and of blocking
   terrain (3 doorway, 8 wall) -- all waived when the creature sees
   through walls, except plain walls. */
int can_see_coordinate(path_actor far *actor,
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
    int line_shape;
    void far *square_records;
    path_node far *floor_record;
    register int row;
    register int column;

    row = actor->row;
    column = actor->column;
    if (position_in_bounds(row, column) == 0 ||
        __abs__(target_row - row) > QMAJIK_ACTOR_SIGHT_RADIUS ||
        __abs__(target_column - column) > QMAJIK_ACTOR_SIGHT_RADIUS ||
        (actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0)
        return 0;

    threshold = effective_seeing(actor);
    threshold = QMAJIK_PERCENT_ROLL_FACES - threshold;
    if (noticing_roll(target_row, target_column) < threshold)
        return 0;
    if ((actor->state_flags & QMAJIK_CREATURE_SEES_THROUGH_WALLS) != 0)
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
        line_shape = QMAJIK_LINE_SHAPE_DIAGONAL;
    if (column_delta > row_delta)
        line_shape = QMAJIK_LINE_SHAPE_COLUMN_MAJOR;
    if (row_delta > column_delta)
        line_shape = QMAJIK_LINE_SHAPE_ROW_MAJOR;
    if (row_delta == 0)
        line_shape = QMAJIK_LINE_SHAPE_SINGLE_ROW;
    if (column_delta == 0)
        line_shape = QMAJIK_LINE_SHAPE_SINGLE_COLUMN;

    row_delta = remaining_row;
    column_delta = remaining_column;
    while (remaining_row != 0 || remaining_column != 0) {
        switch (line_shape) {
        case QMAJIK_LINE_SHAPE_DIAGONAL:
            row += row_step;
        case QMAJIK_LINE_SHAPE_SINGLE_ROW:
            column += column_step;
            break;
        case QMAJIK_LINE_SHAPE_SINGLE_COLUMN:
            row += row_step;
            break;
        case QMAJIK_LINE_SHAPE_COLUMN_MAJOR:
            column += column_step;
            row = (line_constant - row_delta * column) /
                  (column_delta * -1);
            break;
        case QMAJIK_LINE_SHAPE_ROW_MAJOR:
            row += row_step;
            column = (column_delta * row + line_constant) / row_delta;
            break;
        }

        remaining_row = target_row - row;
        remaining_column = target_column - column;

        square_records =
            path_field_lists[path_grid[row][column].record_list];
        if (find_record_by_kind(square_records, QMAJIK_EFFECT_BLOCKS_CELL) != 0 &&
            ignores_obstacles == 0)
            goto path_blocked;

        floor_record =
            path_object_lists[path_grid[row][column].floor_list];
        while (floor_record != 0) {
            if (find_record_by_kind(floor_record->contents, QMAJIK_EFFECT_BLOCKS_CELL) != 0 &&
                find_record_by_kind(
                    floor_record->contents,
                    QMAJIK_EFFECT_SEE_THROUGH_OBSTACLE) == 0 &&
                ignores_obstacles == 0)
                goto path_blocked;
            floor_record = floor_record->next;
        }

        terrain_kind = path_grid[row][column].terrain;
        if ((terrain_kind == QMAJIK_TERRAIN_WALLED &&
             ignores_obstacles == 0) ||
            terrain_kind == QMAJIK_TERRAIN_WALL)
            goto path_blocked;
        continue;

path_blocked:
        if (remaining_row != 0 || remaining_column != 0)
            return 0;
        return 1;
    }
    return 1;
}
