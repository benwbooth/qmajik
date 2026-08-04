#include "gstate.h"
/* Ten made things placed on the map, recovered from MAJIK.EXE. */

#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + 288U))
extern void far *manufacture_item();
extern int place_on_map();

/* Make ten class-9, kind-7 things at the dungeon level - the maker's
   variant and both choices left to it (-1) - and set each down on the
   map; row and column nought let the placement search roam. */
int populate_ten_unnamed_actors(void)
{
    int index;
    void far *object;

    for (index = 0; index < 10; ++index) {
        object = manufacture_item(9, 7, -1, current_level, -1, -1);
        if (object != 0)
            place_on_map(0, 0, object);
    }
    return 0;
}
