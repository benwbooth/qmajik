#include "qapi.h"
#include "gstate.h"
/* Grid-neighbourhood counts and the noticing roll recovered from MAJIK.EXE. */

enum grid_topology_rule {
    QMAJIK_FIRST_RING_DIRECTION = 1,
    QMAJIK_DIRECTION_RING_END = 9,
    QMAJIK_REQUIRED_KIND_TRANSITIONS = 4,
    QMAJIK_NOTICE_FIRST_DEPTH_BAND = 7,
    QMAJIK_NOTICE_SECOND_DEPTH_BAND = 12,
    QMAJIK_NOTICE_THIRD_DEPTH_BAND = 17,
    QMAJIK_NOTICE_FIRST_DEPTH_SCORE = 100,
    QMAJIK_NOTICE_SECOND_DEPTH_SCORE = 75,
    QMAJIK_NOTICE_THIRD_DEPTH_SCORE = 50,
    QMAJIK_NOTICE_DEEPEST_SCORE = 25
};

extern unsigned char floor_list_table;
/* The topology code treats the canonical grid's list indexes as unsigned. */
#define grid_cells ((qmajik_index_row far *)shared_game_state.grid)

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
/* Count the neighbours of a kind-2 square whose own kind word is 2,
   walking the eight directions in ring order. */
int count_adjacent_kind_two(int row, int column)
{
    register int direction;
    register int count;
    int index;

    if (grid_cells[row][column].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 0;
    direction = QMAJIK_FIRST_RING_DIRECTION;
    count = 0;
    for (index = QMAJIK_FIRST_RING_DIRECTION;
         index < QMAJIK_DIRECTION_RING_END; ++index) {
        if (grid_cells[shared_game_state.row_steps[direction] + row]
                [shared_game_state.column_steps[direction] + column].terrain ==
            QMAJIK_TERRAIN_OCCUPIED)
            ++count;
        direction = shared_game_state.direction_turns[direction].left_turn;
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

    if (grid_cells[row][column].terrain == QMAJIK_TERRAIN_OCCUPIED) {
        direction = QMAJIK_FIRST_RING_DIRECTION;
        count = 0;
        for (index = QMAJIK_FIRST_RING_DIRECTION;
             index < QMAJIK_DIRECTION_RING_END; ++index) {
            first_kind = grid_cells[
                             shared_game_state.row_steps[direction] + row]
                             [shared_game_state.column_steps[direction] +
                              column].terrain;
            second_kind =
                grid_cells[shared_game_state.row_steps[
                               shared_game_state.direction_turns[direction]
                                   .left_turn] + row]
                    [shared_game_state.column_steps[
                         shared_game_state.direction_turns[direction]
                             .left_turn] + column].terrain;
            if (first_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (second_kind == QMAJIK_TERRAIN_WALLED ||
                 second_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            if (second_kind == QMAJIK_TERRAIN_OCCUPIED &&
                (first_kind == QMAJIK_TERRAIN_WALLED ||
                 first_kind == QMAJIK_TERRAIN_WALL))
                ++count;
            direction = shared_game_state.direction_turns[direction].left_turn;
        }
        if (count == QMAJIK_REQUIRED_KIND_TRANSITIONS)
            return 1;
    }
    return 0;
}
#endif

/* The record-list table pointer at 0x40AD2 (floor_list_table + 8). */
#define item_groups \
    (*(qmajik_effect_record far * far * near *)(&floor_list_table + 8U))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
/* The noticing roll (image 0x23760, catalog 17 NOTICING_ROLL): the
   magnitude of a kind-0x25 (light) record on the square's record list,
   plus a base that falls with depth (100/75/50/25 at levels
   <7/<12/<17/deeper). */
int noticing_roll(int row, int column)
{
    qmajik_effect_record far *node;
    register int notice_score;

    node = item_groups[grid_cells[row][column].record_list];
    notice_score = 0;
    while (node != 0) {
        if (node->kind == QMAJIK_EFFECT_CELL_LIGHT) {
            notice_score += node->magnitude;
            break;
        }
        node = node->next;
    }
    if (shared_game_state.dungeon_level < QMAJIK_NOTICE_FIRST_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_FIRST_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_SECOND_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_SECOND_DEPTH_SCORE;
    else if (shared_game_state.dungeon_level <
             QMAJIK_NOTICE_THIRD_DEPTH_BAND)
        notice_score += QMAJIK_NOTICE_THIRD_DEPTH_SCORE;
    else
        notice_score += QMAJIK_NOTICE_DEEPEST_SCORE;
    return notice_score;
}
#endif
