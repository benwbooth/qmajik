#include "gstate.h"
/* Four-armed corridor room with a hoard recovered from MAJIK.EXE. */

/* One entry of the direction ring at DGROUP+0x38 (0x405A8): next names
   another direction; stepping next-of-next turns a quarter of the way
   around, which is how the four arms land at right angles. */
struct direction_link {
    int next;
    int spare; /* undetermined second word of a ring entry */
};

extern int random_below(int upper);
extern int paint_directional_wedge(int row, int column, int direction,
                             int distance);
#define direction_links \
    ((struct direction_link far *)(QMAJIK_GAME_DATA_BASE + 56U))
#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))
extern int create_random_records();

/* Dig four corridors out of a point at right angles and drop a hoard
   there (the mapall TU's carve_radial_wedges_and_scatter). The reach is
   d5+5 and the first direction a d9 with the middle rerolled; each
   further arm is the ring's next-of-next. The hoard (create_random_records,
   the dropper at 1511:172C) is level/20+1 pieces made at level+2.
   Answers whether any arm met something already marked. */
int place_surrounding_map_features(int row, int column)
{
    int hit_something;
    int reach;
    register int direction;
    register int arm;

    hit_something = 0;
    reach = random_below(5) + 5;
    while ((direction = random_below(9)) == 5)
        ;

    for (arm = 0; arm < 4; ++arm) {
        if (paint_directional_wedge(row, column, direction, reach) != 0)
            hit_something = 1;
        direction = direction_links[direction_links[direction].next].next;
    }
    create_random_records(current_level + 2,
                                  current_level / 20 + 1,
                                  row, column);
    return hit_something;
}
