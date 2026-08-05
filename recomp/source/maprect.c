#include "qapi.h"
#include "gstate.h"
/* Random corridor web for the corridor-only layout, recovered from MAJIK.EXE. */

#ifndef __clang__
extern int random_below(int upper);
#endif
/* carve_map_line is the Bresenham corridor digger (the mapall TU binds
   it to generate_terrain_path); the x names follow the grid's long
   axis, its row index. */
#ifndef __clang__
extern int carve_map_line(int x1, int y1, int x2, int y2, int kind);
#endif
#ifndef __clang__
extern int normalize_map_state_six(void);
#endif
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))

/* Dig level+10 corridors between random in-bounds points (no stop
   kind), then fold the plain squares (kind 6) back to open floor. The
   corridor-only layout is built from this alone. */
int create_random_map_paths(void)
{
    register int path;
    register int first_x;
    int first_y;
    int second_x;
    int second_y;

    for (path = 0; path < current_level + 10; ++path) {
        first_x = random_below(96) + 1;
        first_y = random_below(46) + 1;
        second_x = random_below(96) + 1;
        second_y = random_below(46) + 1;
        carve_map_line(first_x, first_y, second_x, second_y, 0);
    }
    normalize_map_state_six();
    return 0;
}
