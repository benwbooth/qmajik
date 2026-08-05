#include "qapi.h"
#include "gstate.h"
/* Directional terrain-path selection recovered from MAJIK.EXE. */

enum terrain_direction_result {
    TERRAIN_DIRECTION_STOP = -1,
    TERRAIN_DIRECTION_NONE = 0,
    TERRAIN_CLASS_TWO_WAY = 2,
    TERRAIN_CLASS_THREE_WAY = 3
};

extern unsigned char floor_list_table;
#define dirpath_shared shared_game_state
#define dirpath_object_groups \
    (*(qmajik_pool_record far * far * near *)&floor_list_table)
#define dirpath_actor_groups \
    (*(void far * far * near *)(&floor_list_table + 4U))
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifdef QMAJIK_PATH_TRANSLATION_UNIT
#define classify_direction_terrain count_adjacent_kind_two
#define direction_position_is_valid has_four_kind_transitions
#define direction_path_flag has_two_open_directions
#else
#ifndef __clang__
extern int classify_direction_terrain(int row, int column);
#endif
#ifndef __clang__
extern int direction_position_is_valid(int row, int column);
#endif
#ifndef __clang__
extern int direction_path_flag();
#endif
#endif

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
/* Numpad-direction opposites (10 - direction), at type bytes +6605. */
#define direction_roots ((int near *)(QMAJIK_TYPE_BYTES + 6605))
#else
int direction_roots[QMAJIK_DIRECTION_TABLE_ENTRIES];
#endif

/* Steer a directed walk standing at the actor's square and heading in
   `direction`.  Returns -1 to stop the walk: something lies on the
   current square whose chain has no concealed-item marker, a creature holds
   the square ahead, or the corridor/terrain rules refuse the move.
   Returns a positive direction to continue in — possibly a turn found
   by chaining through the turn-direction nodes when a wall or doorway
   (walled or wall terrain) is ahead.  The middle classify call on the square
   behind is made and its result discarded, as in the original. */
int select_terrain_direction(qmajik_actor far *actor,
                             register int direction)
{
    int terrain;
    int current_class;
    int forward_class;
    int path_flag;
    int second_direction;
    register int first_direction;

    if (dirpath_object_groups[
            dirpath_shared.grid[actor->row][actor->column].floor_list] != 0) {
        if (find_record_by_kind(
                dirpath_object_groups[
                    dirpath_shared.grid[actor->row][actor->column].floor_list]
                    ->contents,
                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
            return TERRAIN_DIRECTION_STOP;
    }

    if (dirpath_actor_groups[
            dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[direction]]
                [actor->column + dirpath_shared.column_steps[direction]]
                .creature] != 0)
        return TERRAIN_DIRECTION_STOP;

    terrain = dirpath_shared.grid[
        actor->row + dirpath_shared.row_steps[direction]]
        [actor->column + dirpath_shared.column_steps[direction]].terrain;
    path_flag = direction_path_flag(actor->row, actor->column, direction);

    if (terrain == QMAJIK_TERRAIN_WALLED || terrain == QMAJIK_TERRAIN_WALL) {
        if (path_flag == 0)
            return TERRAIN_DIRECTION_STOP;

        first_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[direction_roots[direction]].left_turn]
            .left_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[first_direction]]
                [actor->column + dirpath_shared.column_steps[first_direction]]
                .terrain != QMAJIK_TERRAIN_OCCUPIED)
            first_direction = TERRAIN_DIRECTION_NONE;

        if (first_direction == TERRAIN_DIRECTION_NONE) {
            first_direction = dirpath_shared.direction_turns[
                dirpath_shared.direction_turns[
                    dirpath_shared.direction_turns[direction_roots[direction]]
                        .left_turn]
                    .left_turn]
                .left_turn;
            if (dirpath_shared.grid[
                    actor->row + dirpath_shared.row_steps[first_direction]]
                    [actor->column +
                     dirpath_shared.column_steps[first_direction]]
                    .terrain != QMAJIK_TERRAIN_OCCUPIED)
                first_direction = TERRAIN_DIRECTION_NONE;
        }

        second_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[direction_roots[direction]].right_turn]
            .right_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[second_direction]]
                [actor->column + dirpath_shared.column_steps[second_direction]]
                .terrain == QMAJIK_TERRAIN_OCCUPIED)
            goto second_direction_found;

        second_direction = dirpath_shared.direction_turns[
            dirpath_shared.direction_turns[
                dirpath_shared.direction_turns[direction_roots[direction]].right_turn]
                .right_turn]
            .right_turn;
        if (dirpath_shared.grid[
                actor->row + dirpath_shared.row_steps[second_direction]]
                [actor->column + dirpath_shared.column_steps[second_direction]]
                .terrain != QMAJIK_TERRAIN_OCCUPIED)
            goto second_direction_missing;

second_direction_found:
        if (first_direction != TERRAIN_DIRECTION_NONE)
            return TERRAIN_DIRECTION_STOP;
        return second_direction;

second_direction_missing:
        if (first_direction == TERRAIN_DIRECTION_NONE)
            return TERRAIN_DIRECTION_STOP;
        return first_direction;
    }

    current_class = classify_direction_terrain(actor->row, actor->column);
    classify_direction_terrain(
        actor->row - dirpath_shared.row_steps[direction],
        actor->column - dirpath_shared.column_steps[direction]);
    forward_class = classify_direction_terrain(
        actor->row + dirpath_shared.row_steps[direction],
        actor->column + dirpath_shared.column_steps[direction]);

    if (path_flag != 0) {
        if (current_class == TERRAIN_CLASS_TWO_WAY)
            return direction;
        if (current_class == TERRAIN_CLASS_THREE_WAY &&
            forward_class == TERRAIN_CLASS_TWO_WAY)
            return direction;
        if (direction_position_is_valid(
                actor->row + dirpath_shared.row_steps[direction],
                actor->column + dirpath_shared.column_steps[direction]) == 0)
            return TERRAIN_DIRECTION_STOP;
        if (current_class < forward_class)
            return TERRAIN_DIRECTION_STOP;
    }
    if (path_flag != 0)
        return direction;
    if (direction_path_flag(
            actor->row + dirpath_shared.row_steps[direction],
            actor->column + dirpath_shared.column_steps[direction]) != 0)
        return TERRAIN_DIRECTION_STOP;
    return direction;
}
