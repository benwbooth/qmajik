#ifndef QMAJIK_MAP_TYPES_H
#define QMAJIK_MAP_TYPES_H

#include "qconst.h"

/*
 * Canonical layouts for the two grids shared by the game systems.
 * The dungeon grid is 100 rows by 50 columns with an eight-byte cell;
 * the display grid stores the visible glyph and its redraw/seen flags.
 */
typedef struct qmajik_map_cell {
    int floor_list;
    int creature;
    int record_list;
    int terrain;
} qmajik_map_cell;

typedef qmajik_map_cell qmajik_map_row[QMAJIK_MAP_COLUMNS];

typedef struct qmajik_map_grid_row {
    qmajik_map_cell cells[QMAJIK_MAP_COLUMNS];
} qmajik_map_grid_row;

typedef struct qmajik_display_cell {
    unsigned char glyph;
    unsigned char flags;
} qmajik_display_cell;

typedef qmajik_display_cell qmajik_display_row[QMAJIK_MAP_COLUMNS];

typedef struct qmajik_display_grid_row {
    qmajik_display_cell cells[QMAJIK_MAP_COLUMNS];
} qmajik_display_grid_row;

/* Word-sized coordinates used by helpers that return a row/column pair. */
typedef struct qmajik_map_position {
    unsigned int row;
    unsigned int column;
} qmajik_map_position;

#endif
