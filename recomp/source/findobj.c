#include "qapi.h"
#include "gstate.h"
/* Expanding random map-object search recovered from MAJIK.EXE. */

enum nearby_object_search_rule {
    QMAJIK_NEARBY_INITIAL_RADIUS = 2,
    QMAJIK_NEARBY_RADIUS_GROWTH = 2,
    QMAJIK_NEARBY_ATTEMPTS_PER_RADIUS = 16,
    QMAJIK_NEARBY_MAXIMUM_RADIUS = 16
};

extern unsigned char floor_list_table;
/* The floor-list table at 0x40ACA (catalog section 9). */
#define object_table \
    (*(qmajik_item far * far * far *)&floor_list_table)
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern int position_in_bounds(int row, int column);
#endif

/* Random search for something lying near the given centre: throws darts
   inside a square reach that expands after each bounded set of in-bounds
   misses, answering the first square whose floor list is occupied, or null
   once the maximum reach is exhausted. */
qmajik_item far *find_random_nearby_object(int far *center_row,
                                           int far *center_column)
{
    int selected_column;
    int attempts;
    qmajik_item far *found_object;
    register int radius;
    register int selected_row;

    found_object = 0;
    radius = QMAJIK_NEARBY_INITIAL_RADIUS;

    do {
        selected_row = radius -
            random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
            *center_row;
        selected_column = radius -
            random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
                          *center_column;
    } while (position_in_bounds(selected_row, selected_column) == 0);

    goto reset_attempts;

retry_check:
    if (attempts >= QMAJIK_NEARBY_ATTEMPTS_PER_RADIUS)
        goto grow_radius;

retry_position:
    selected_row = radius -
        random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
        *center_row;
    selected_column = radius -
        random_below(radius * QMAJIK_NEARBY_RADIUS_GROWTH - 1) +
                      *center_column;
    if (position_in_bounds(selected_row, selected_column) == 0)
        goto retry_position;
    attempts++;
    goto lookup_object;

grow_radius:
    radius += QMAJIK_NEARBY_RADIUS_GROWTH;

reset_attempts:
    attempts = 0;

lookup_object:
    if ((found_object = object_table[
             shared_game_state.grid[selected_row][selected_column]
                 .floor_list]) != 0 ||
        radius >= QMAJIK_NEARBY_MAXIMUM_RADIUS) {
        if (found_object != 0)
            return found_object;
        return 0;
    }
    goto retry_check;
}
