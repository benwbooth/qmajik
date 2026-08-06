#ifndef QMAJIK_MAP_LEAF_INTERNALS_H
#define QMAJIK_MAP_LEAF_INTERNALS_H

#define terrain_grid \
    (*(qmajik_display_grid_row far * near *) \
        QMAJIK_GAME_DATA_ADDRESS(QMAJIK_TERRAIN_POINTER_OFFSET))

#define map_grid \
    (*(qmajik_map_grid_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))

#endif
