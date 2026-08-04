#include "gstate.h"
/* Directional terrain-path selection recovered from MAJIK.EXE. */

struct dirpath_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct dirpath_cell {
    unsigned object_group;
    unsigned actor_group;
    unsigned field_group;
    int kind;
};

typedef struct dirpath_cell dirpath_row[50];

struct dirpath_direction_node {
    int first;
    int second;
};

struct dirpath_shared_state {
    char unused_0000[0x10];
    int column_offsets[10];
    int row_offsets[10];
    struct dirpath_direction_node direction_nodes[52];
    dirpath_row far *map;
};

struct dirpath_object {
    char unused_00[0x14];
    void far *records;
};

extern struct dirpath_shared_state dirpath_shared;
extern struct dirpath_object far * far *dirpath_object_groups;
extern void far * far *dirpath_actor_groups;
extern unsigned char actor_detach_error;
#define dirpath_shared \
    (*(struct dirpath_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define dirpath_object_groups \
    (*(struct dirpath_object far * far * near *)&actor_detach_error)
#define dirpath_actor_groups \
    (*(void far * far * near *)(&actor_detach_error + 4U))
extern void far *find_record_by_key_8();
#ifdef QMAJIK_PATH_TRANSLATION_UNIT
#define classify_direction_terrain count_adjacent_kind_two
#define direction_position_is_valid has_four_kind_transitions
#define direction_path_flag has_two_open_directions
#else
extern int classify_direction_terrain(int row, int column);
extern int direction_position_is_valid(int row, int column);
extern int direction_path_flag();
#endif

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define direction_roots ((int near *)(QMAJIK_TYPE_BYTES + 6605))
#else
int direction_roots[10];
#endif

int select_terrain_direction(struct dirpath_actor far *actor,
                             register int direction)
{
    int terrain;
    int current_class;
    int forward_class;
    int path_flag;
    int second_direction;
    register int first_direction;

    if (dirpath_object_groups[
            dirpath_shared.map[actor->row][actor->column].object_group] != 0) {
        if (find_record_by_key_8(
                dirpath_object_groups[
                    dirpath_shared.map[actor->row][actor->column].object_group]
                    ->records,
                0x55) == 0)
            return -1;
    }

    if (dirpath_actor_groups[
            dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[direction]]
                [actor->column + dirpath_shared.column_offsets[direction]]
                .actor_group] != 0)
        return -1;

    terrain = dirpath_shared.map[
        actor->row + dirpath_shared.row_offsets[direction]]
        [actor->column + dirpath_shared.column_offsets[direction]].kind;
    path_flag = direction_path_flag(actor->row, actor->column, direction);

    if (terrain == 3 || terrain == 8) {
        if (path_flag == 0)
            return -1;

        first_direction = dirpath_shared.direction_nodes[
            dirpath_shared.direction_nodes[direction_roots[direction]].first]
            .first;
        if (dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[first_direction]]
                [actor->column + dirpath_shared.column_offsets[first_direction]]
                .kind != 2)
            first_direction = 0;

        if (first_direction == 0) {
            first_direction = dirpath_shared.direction_nodes[
                dirpath_shared.direction_nodes[
                    dirpath_shared.direction_nodes[direction_roots[direction]]
                        .first]
                    .first]
                .first;
            if (dirpath_shared.map[
                    actor->row + dirpath_shared.row_offsets[first_direction]]
                    [actor->column +
                     dirpath_shared.column_offsets[first_direction]]
                    .kind != 2)
                first_direction = 0;
        }

        second_direction = dirpath_shared.direction_nodes[
            dirpath_shared.direction_nodes[direction_roots[direction]].second]
            .second;
        if (dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[second_direction]]
                [actor->column + dirpath_shared.column_offsets[second_direction]]
                .kind == 2)
            goto second_direction_found;

        second_direction = dirpath_shared.direction_nodes[
            dirpath_shared.direction_nodes[
                dirpath_shared.direction_nodes[direction_roots[direction]].second]
                .second]
            .second;
        if (dirpath_shared.map[
                actor->row + dirpath_shared.row_offsets[second_direction]]
                [actor->column + dirpath_shared.column_offsets[second_direction]]
                .kind != 2)
            goto second_direction_missing;

second_direction_found:
        if (first_direction != 0)
            return -1;
        return second_direction;

second_direction_missing:
        if (first_direction == 0)
            return -1;
        return first_direction;
    }

    current_class = classify_direction_terrain(actor->row, actor->column);
    classify_direction_terrain(
        actor->row - dirpath_shared.row_offsets[direction],
        actor->column - dirpath_shared.column_offsets[direction]);
    forward_class = classify_direction_terrain(
        actor->row + dirpath_shared.row_offsets[direction],
        actor->column + dirpath_shared.column_offsets[direction]);

    if (path_flag != 0) {
        if (current_class == 2)
            return direction;
        if (current_class == 3 && forward_class == 2)
            return direction;
        if (direction_position_is_valid(
                actor->row + dirpath_shared.row_offsets[direction],
                actor->column + dirpath_shared.column_offsets[direction]) == 0)
            return -1;
        if (current_class < forward_class)
            return -1;
    }
    if (path_flag != 0)
        return direction;
    if (direction_path_flag(
            actor->row + dirpath_shared.row_offsets[direction],
            actor->column + dirpath_shared.column_offsets[direction]) != 0)
        return -1;
    return direction;
}
