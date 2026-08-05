#include "qapi.h"
#include "gstate.h"
/* Manufacture a fixed batch of items and scatter them on the map. */

#define current_level (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_DUNGEON_LEVEL_OFFSET))
#ifndef __clang__
extern void far *manufacture_item();
#endif
#ifndef __clang__
extern int place_on_map();
#endif

/* Make ten class-9, kind-7 things at the dungeon level - the maker's
   variant and both choices left to it (-1) - and set each down on the
   map; row and column nought let the placement search roam. */
int place_ten_generated_items(void)
{
    int index;
    void far *object;

    for (index = 0; index < QMAJIK_SCATTERED_ITEM_COUNT; ++index) {
        object = manufacture_item(QMAJIK_SCATTERED_ITEM_CLASS,
                                  QMAJIK_SCATTERED_ITEM_KIND,
                                  QMAJIK_RANDOM_CHOICE,
                                  current_level,
                                  QMAJIK_RANDOM_CHOICE,
                                  QMAJIK_RANDOM_CHOICE);
        if (object != 0)
            place_on_map(0, 0, object);
    }
    return 0;
}
