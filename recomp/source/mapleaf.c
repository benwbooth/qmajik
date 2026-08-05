#include "qapi.h"
#include "gstate.h"
/* Terrain-screen and map-grid leaf routines recovered from MAJIK.EXE. */
#ifndef QMAJIK_MAPLEAF_COMMON
#define QMAJIK_MAPLEAF_COMMON

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define terrain_grid (*(qmajik_display_grid_row far * near *)QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))
#else
qmajik_display_grid_row far *terrain_grid;
#endif

#endif

#define map_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_GAME_INITIALIZATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Blank every drawn cell and mark it changed, forcing a full redraw. */
int clear_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            terrain_grid[row].cells[column].glyph = ' ';
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
        }
    }
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Mark every drawn cell changed without blanking it. */
int mark_terrain_grid(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            terrain_grid[row].cells[column].flags |= QMAJIK_TERRAIN_CHANGED;
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MAP_GENERATION
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* True when both vertical or both horizontal neighbours of a square
   are kind 3 or kind 8. */
int map_has_opposite_open_neighbors(int row, int column)
{
    int state;

    return (((state = map_grid[row + 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row - 1].cells[column].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL)) ||
           (((state = map_grid[row].cells[column + 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL) &&
            ((state = map_grid[row].cells[column - 1].terrain) == QMAJIK_TERRAIN_WALLED ||
             state == QMAJIK_TERRAIN_WALL));
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Rewrite every kind-6 (plain) square to kind 2. */
int normalize_map_state_six(void)
{
    int row;
    int column;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row) {
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_PLAIN)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_OCCUPIED;
        }
    }
    return 0;
}

/* Rewrite every kind-8 square inside the map border to kind 3. */
int normalize_inner_map_state_eight(void)
{
    int row;
    int column;

    for (row = 1; row < QMAJIK_LAST_MAP_ROW; ++row) {
        for (column = 1; column < QMAJIK_LAST_MAP_COLUMN; ++column) {
            if (map_grid[row].cells[column].terrain == QMAJIK_TERRAIN_WALL)
                map_grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
        }
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
/* True when the full three-by-three neighbourhood is walled terrain. */
int map_neighborhood_is_walled(int row, int column)
{
    int row_offset;
    int column_offset;

    for (row_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
         row_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++row_offset) {
        for (column_offset = QMAJIK_NEIGHBOR_OFFSET_MINIMUM;
             column_offset < QMAJIK_NEIGHBOR_OFFSET_END; ++column_offset) {
            if (map_grid[row + row_offset].cells[column + column_offset].terrain !=
                QMAJIK_TERRAIN_WALLED)
                return 0;
        }
    }
    return 1;
}
#endif
