#include "gstate.h"
/* Random map-path driver recovered from MAJIK.EXE. */

extern int random_below(int upper);
extern int carve_map_line(int x1, int y1, int x2, int y2, int kind);
extern int normalize_map_state_six(void);
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))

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
