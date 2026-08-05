#include "qapi.h"
#include "gstate.h"
/* Square occupancy, sight, and random creature placement recovered
   from MAJIK.EXE. */

#ifndef QMAJIK_CELLPATH_COMMON
#define QMAJIK_CELLPATH_COMMON

#ifdef QMAJIK_CELL_TRANSLATION_UNIT
#define add_cell_payload(row, column, payload)                 \
    add_actor_to_cell(                                         \
        (row), (column), (struct added_actor far *)(payload))
#else
#ifndef __clang__
extern int add_cell_payload(int row, int column, void far *payload);
#endif
#endif
#ifdef QMAJIK_NATIVE_DATA_CELL
/* Record 0x4_0AD2, creature 0x4_0ACE and floor 0x4_0ACA list tables. */
#define floor_object_table (*(qmajik_item far * far * near *)((unsigned char near *)&cell_list_data_base + 18))
#define creature_list_table_anchor (*(void far * near *)((unsigned char near *)&cell_list_data_base + 14))
#define object_table (*(qmajik_item far * far * near *)((unsigned char near *)&cell_list_data_base + 10))
#else
qmajik_item far * far *floor_object_table;
void far *creature_list_table_anchor;
qmajik_item far * far *object_table;
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Answer whether a square can take a placed thing: rows 1..99 and
   columns 1..49 only; terrain 3 and 8 block, an occupying creature
   blocks, and so does any floor item bearing a kind-0x45c
   (blocks-placement) effect. */
int cell_accepts_object(int row, int column)
{
    qmajik_item far *cursor;
    void far *effects;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].creature != 0)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto accepted;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    effects = cursor->effects;
    if (effects == 0)
        goto next_object;
    if (find_record_by_kind(effects, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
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

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Answer whether sight passes a square: bounds and terrain as above;
   any floor item whose effects carry kind 0x45c blocks.  Of the
   square's record list only the first record's kind is tested — the
   advance below it never loops, kept as recovered. */
int cell_transmits_sight(int row, int column)
{
    qmajik_item far *cursor;
    qmajik_item far *floor_object;

    if (row <= 0)
        goto blocked;
    if (row > QMAJIK_LAST_MAP_ROW)
        goto blocked;
    if (column <= 0)
        goto blocked;
    if (column > QMAJIK_LAST_MAP_COLUMN)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALLED)
        goto blocked;
    if (shared_game_state.grid[row][column].terrain ==
            QMAJIK_TERRAIN_WALL)
        goto blocked;
    if (shared_game_state.grid[row][column].floor_list == 0)
        goto check_floor;

    cursor = object_table[
        shared_game_state.grid[row][column].floor_list];
    goto test_object;

scan_object:
    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
        goto blocked;
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

check_floor:
    if (shared_game_state.grid[row][column].record_list == 0)
        goto accepted;
    floor_object = floor_object_table[
        shared_game_state.grid[row][column].record_list];
    if (floor_object == 0)
        goto accepted;
    if (find_record_by_kind(floor_object, QMAJIK_EFFECT_BLOCKS_CELL) == 0)
        goto next_floor_object;

blocked:
    return 0;

next_floor_object:
    floor_object = floor_object->next;

accepted:
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Stand a creature on the given square when it names one and no
   creature holds it; otherwise roll random in-bounds squares until
   one is open floor (terrain 2), free of creatures, and free of
   kind-0x45c floor items, and stand it there. */
int place_cell_payload(int row, int column, void far *payload)
{
    int occupied;
    qmajik_item far *cursor;
    register int selected_row;
    register int selected_column;

    if (row != 0 && column != 0 &&
        shared_game_state.grid[row][column].creature == 0) {
        add_cell_payload(row, column, payload);
    } else {
        do {
            do {
                do {
                    selected_row = random_below(QMAJIK_INTERIOR_ROW_CHOICES);
                    selected_column = random_below(QMAJIK_INTERIOR_COLUMN_CHOICES);
                } while (position_in_bounds(selected_row, selected_column) == 0);
                occupied = 0;
            } while (shared_game_state.grid[selected_row][selected_column].terrain != QMAJIK_TERRAIN_OCCUPIED ||
                     shared_game_state.grid[selected_row][selected_column].creature != 0);

            if ((cursor = object_table[
                     shared_game_state.grid[selected_row][selected_column]
                         .floor_list]) != 0) {
                while (cursor != 0) {
                    if (find_record_by_kind(cursor->effects, QMAJIK_EFFECT_BLOCKS_CELL) != 0)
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
