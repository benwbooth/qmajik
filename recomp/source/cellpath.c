#include "gstate.h"
/* Square occupancy, sight, and random creature placement recovered
   from MAJIK.EXE. */

#ifndef QMAJIK_CELLPATH_COMMON
#define QMAJIK_CELLPATH_COMMON

/* Item/record view of a floor or field record; only the link and the
   effect chain matter here. */
struct object_node {
    struct object_node far *next;       /* +0x00 chain link */
    char before_effects[16];            /* +0x04 backward link and item fields */
    void far *effects;                  /* +0x14 the record's effect chain */
};

/* Grid entry (8 bytes per map square, recomp/NAMING.md). */
struct map_cell {
    int floor_list;                     /* +0x00 floor-list table index */
    int creature;                       /* +0x02 creature-list table index */
    int record_list;                    /* +0x04 record-list table index */
    int terrain;                        /* +0x06 the position's kind word */
};

typedef struct map_cell map_row[50];

/* Game-state block view; only the grid pointer at +0x108 is read. */
struct shared_map_state_record {
    char before_cells[0x108];           /* the game-state block head — unread here */
    map_row far *map_cells;             /* +0x108 the grid pointer */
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
/* Record 0x4_0AD2, creature 0x4_0ACE and floor 0x4_0ACA list tables. */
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
/* Answer whether a square can take a placed thing: rows 1..99 and
   columns 1..49 only; terrain 3 and 8 block, an occupying creature
   blocks, and so does any floor item bearing a kind-0x45c
   (blocks-placement) effect. */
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
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].terrain == 3)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].terrain == 8)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].creature != 0)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].floor_list == 0)
        goto accepted;

    cursor = object_table[
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].floor_list];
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
/* Answer whether sight passes a square: bounds and terrain as above;
   any floor item whose effects carry kind 0x45c blocks.  Of the
   square's record list only the first record's kind is tested — the
   advance below it never loops, kept as recovered. */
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
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].terrain == 3)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].terrain == 8)
        goto blocked;
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].floor_list == 0)
        goto check_floor;

    cursor = object_table[
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].floor_list];
    goto test_object;

scan_object:
    if (find_record_by_key_8(cursor->effects, 0x45c) != 0)
        goto blocked;
    cursor = cursor->next;

test_object:
    if (cursor != 0)
        goto scan_object;

check_floor:
    if (CELLPATH_SHARED_MAP_STATE.map_cells[row][column].record_list == 0)
        goto accepted;
    floor_object = floor_object_table[
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].record_list];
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
/* Stand a creature on the given square when it names one and no
   creature holds it; otherwise roll random in-bounds squares until
   one is open floor (terrain 2), free of creatures, and free of
   kind-0x45c floor items, and stand it there. */
int place_cell_payload(int row, int column, void far *payload)
{
    int occupied;
    struct object_node far *cursor;
    register int selected_row;
    register int selected_column;

    if (row != 0 && column != 0 &&
        CELLPATH_SHARED_MAP_STATE.map_cells[row][column].creature == 0) {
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
                         .map_cells[selected_row][selected_column].terrain != 2 ||
                     CELLPATH_SHARED_MAP_STATE
                         .map_cells[selected_row][selected_column].creature != 0);

            if ((cursor = object_table[
                     CELLPATH_SHARED_MAP_STATE
                         .map_cells[selected_row][selected_column]
                         .floor_list]) != 0) {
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
