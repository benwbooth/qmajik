#include "gstate.h"
/* Terrain-screen and map-grid leaf routines recovered from MAJIK.EXE. */
#ifndef QMAJIK_MAPLEAF_COMMON
#define QMAJIK_MAPLEAF_COMMON

/* One cell of the drawn character grid at 0x406AB (catalog 10): the
   glyph shown and its attribute bits. */
struct terrain_cell {
    unsigned char glyph;
    unsigned char attributes;  /* bit 0x01 redraw pending, bit 0x02 seen */
};

struct terrain_row {
    struct terrain_cell cells[50];
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
#ifdef QMAJIK_NATIVE_DATA_C041
#define terrain_grid (*(struct terrain_row far * near *)QMAJIK_ND000_ADDRESS(315))
#else
struct terrain_row far *terrain_grid;
#endif

#endif

/* Eight-byte grid entry (catalog 9); only the kind word at +0x06 is
   read here.  The field keeps its recovered name `state` to match the
   leaves.c definition the umbrella units unify it with. */
struct map_cell {
    unsigned int floor_list;   /* +0x00 slot in the floor-list table (0x40ACA) */
    unsigned int creature;     /* +0x02 slot in the creature-list table (0x40ACE) */
    unsigned int record_list;  /* +0x04 slot in the record-list table (0x40AD2) */
    int state;                 /* +0x06 the square's kind word (2/3/6/8) */
};

struct map_row {
    struct map_cell cells[50];
};

#define map_grid \
    (*(struct map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))

#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x041d
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* Blank every drawn cell and mark it changed, forcing a full redraw. */
int clear_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            terrain_grid[row].cells[column].glyph = ' ';
            terrain_grid[row].cells[column].attributes |= 1;
        }
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Mark every drawn cell changed without blanking it. */
int mark_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < 100; ++row)
        for (column = 0; column < 50; ++column)
            terrain_grid[row].cells[column].attributes |= 1;
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x074e
#if !defined(QMAJIK_PART) || QMAJIK_PART == 1
/* True when both vertical or both horizontal neighbours of a square
   are kind 3 or kind 8. */
int map_has_opposite_open_neighbors(int row, int column)
{
    int state;

    return (((state = map_grid[row + 1].cells[column].state) == 3 || state == 8) &&
            ((state = map_grid[row - 1].cells[column].state) == 3 || state == 8)) ||
           (((state = map_grid[row].cells[column + 1].state) == 3 || state == 8) &&
            ((state = map_grid[row].cells[column - 1].state) == 3 || state == 8));
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == 2
/* Rewrite every kind-6 (plain) square to kind 2. */
int normalize_map_state_six(void)
{
    int row;
    int column;

    for (row = 0; row < 100; ++row) {
        for (column = 0; column < 50; ++column) {
            if (map_grid[row].cells[column].state == 6)
                map_grid[row].cells[column].state = 2;
        }
    }
    return 0;
}

/* Rewrite every kind-8 square inside the map border to kind 3. */
int normalize_inner_map_state_eight(void)
{
    int row;
    int column;

    for (row = 1; row < 99; ++row) {
        for (column = 1; column < 49; ++column) {
            if (map_grid[row].cells[column].state == 8)
                map_grid[row].cells[column].state = 3;
        }
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x2bd6
/* True when the full 3x3 neighbourhood of a square is kind 3. */
int map_neighborhood_is_three(int row, int column)
{
    int row_offset;
    int column_offset;

    for (row_offset = -1; row_offset < 2; ++row_offset) {
        for (column_offset = -1; column_offset < 2; ++column_offset) {
            if (map_grid[row + row_offset].cells[column + column_offset].state != 3)
                return 0;
        }
    }
    return 1;
}
#endif
