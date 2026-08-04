#include "gstate.h"
/* Four-direction map-feature placement recovered from MAJIK.EXE. */

struct direction_link {
    int next;
    int unused;
};

extern int random_below(int upper);
extern int paint_directional_wedge(int row, int column, int direction,
                             int distance);
#define direction_links \
    ((struct direction_link far *)(QMAJIK_GAME_DATA_BASE + 56U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))
extern int create_random_records();

int place_surrounding_map_features(int row, int column)
{
    int found;
    int distance;
    register int direction;
    register int index;

    found = 0;
    distance = random_below(5) + 5;
    while ((direction = random_below(9)) == 5)
        ;

    for (index = 0; index < 4; ++index) {
        if (paint_directional_wedge(row, column, direction, distance) != 0)
            found = 1;
        direction = direction_links[direction_links[direction].next].next;
    }
    create_random_records(current_level + 2,
                                  current_level / 20 + 1,
                                  row, column);
    return found;
}
