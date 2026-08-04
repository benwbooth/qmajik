#include "gstate.h"
/* Map-cell occupancy, sight, and random placement recovered from MAJIK.EXE. */

#ifndef QMAJIK_CELLPATH_COMMON
#define QMAJIK_CELLPATH_COMMON

struct object_node {
    struct object_node far *next;
    char unused_04[16];
    void far *effects;
};

struct map_cell {
    int object_index;
    int actor_index;
    int floor_index;
    int kind;
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
};

#ifdef QMAJIK_CELL_TRANSLATION_UNIT
#define CELLPATH_SHARED_MAP_STATE                              \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define add_cell_payload(row, column, payload)                 \
    add_actor_to_cell(                                         \
        (row), (column), (struct added_actor far *)(payload))
#else
extern struct shared_map_state_record shared_map_state;
#define CELLPATH_SHARED_MAP_STATE shared_map_state
#endif
#ifdef QMAJIK_NATIVE_DATA_CELL
#define floor_object_table (*(struct object_node far * far * near *)((unsigned char near *)&nd002 + 18))
#define unused_object_table (*(void far * near *)((unsigned char near *)&nd002 + 14))
#define object_table (*(struct object_node far * far * near *)((unsigned char near *)&nd002 + 10))
#else
struct object_node far * far *floor_object_table;
void far *unused_object_table;
struct object_node far * far *object_table;
#endif
extern void far *find_record_by_key_8();
extern int random_below(int limit);
extern int position_in_bounds(int row, int column);
#ifndef QMAJIK_CELL_TRANSLATION_UNIT
extern int add_cell_payload(int row, int column, void far *payload);
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
int cell_accepts_object(int row, int column)
{
    struct object_node far *cursor;
    void far *effects;

    if (row <= 0)
        goto blocked;
    if (row > 99)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > 49)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].kind == 3)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].kind == 8)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].actor_index != 0)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].object_index == 0)
        goto accepted;

    cursor = object_table[
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].object_index];
    goto test_object;

scan_object:
    effects = cursor->effects;
    if (effects == 0)
        goto next_object;
    if (find_record_by_key_8(effects, 0x45c) == 0)
        goto next_object;

blocked:
    return 0;

next_object:
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
int cell_transmits_sight(int row, int column)
{
    struct object_node far *cursor;
    struct object_node far *floor_object;

    if (row <= 0)
        goto blocked;
    if (row > 99)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > 49)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].kind == 3)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].kind == 8)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].object_index == 0)
        goto check_floor;

    cursor = object_table[
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].object_index];
    goto test_object;

scan_object:
    if (find_record_by_key_8(cursor->effects, 0x45c) != 0)
        goto blocked;
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

check_floor:
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].floor_index == 0)
        goto accepted;
    floor_object = floor_object_table[
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].floor_index];
    if (floor_object == 0)
        goto accepted;
    if (find_record_by_key_8(floor_object, 0x45c) == 0)
        goto next_floor_object;

blocked:
    return 0;

next_floor_object:
    floor_object = floor_object->next;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 3
int place_cell_payload(int row, int column, void far *payload)
{
    int occupied;
    struct object_node far *cursor;
    register int selected_row;
    register int selected_column;

    if (row != 0 && column != 0 &&
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].actor_index == 0) {
        add_cell_payload(row, column, payload);
    } else {
        do {
            do {
                do {
                    selected_row = random_below(99);
                    selected_column = random_below(49);
                } while (position_in_bounds(selected_row, selected_column) == 0);
                occupied = 0;
            } while (CELLPATH_SHARED_MAP_STATE
                         .map_cells[selected_row][selected_column].kind != 2 ||
                     CELLPATH_SHARED_MAP_STATE
                         .map_cells[selected_row][selected_column].actor_index != 0);

            if ((cursor = object_table[
                     CELLPATH_SHARED_MAP_STATE
                         .map_cells[selected_row][selected_column]
                         .object_index]) != 0) {
                while (cursor != 0) {
                    if (find_record_by_key_8(cursor->effects, 0x45c) != 0)
                        occupied = 1;
                    cursor = cursor->next;
                }
            }
        } while (occupied != 0);
        add_cell_payload(selected_row, selected_column, payload);
    }
    return 0;
}
#endif
