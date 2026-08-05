#include "qapi.h"
#include "qconst.h"
/* Fixed supplies placed after every map, recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *manufacture_item();
#endif
#ifndef __clang__
extern int place_on_map();
#endif

/* Make four class-9 things at the given level - two of kind 6 and two
   of kind 5, the maker's variant and both choices left to it (-1) - and
   set each down on the map; row and column nought let the placement
   search roam. Runs once per generated level, after the actors. */
int spawn_level_supplies(int dungeon_level)
{
    void far *supply_item;
    register int supply_level;

    supply_level = dungeon_level;
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_FIRST_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_FIRST_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_SECOND_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    supply_item = manufacture_item(QMAJIK_LEVEL_SUPPLY_ITEM_CLASS,
                                   QMAJIK_LEVEL_SUPPLY_SECOND_KIND,
                                   QMAJIK_RANDOM_CHOICE, supply_level,
                                   QMAJIK_RANDOM_CHOICE,
                                   QMAJIK_RANDOM_CHOICE);
    place_on_map(0, 0, supply_item);
    return 0;
}
