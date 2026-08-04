/* Four made things placed after every map, recovered from MAJIK.EXE. */

extern void far *manufacture_item();
extern int place_on_map();

/* Make four class-9 things at the given level - two of kind 6 and two
   of kind 5, the maker's variant and both choices left to it (-1) - and
   set each down on the map; row and column nought let the placement
   search roam. Runs once per generated level, after the actors. */
int spawn_four_origin_records(int dungeon_level)
{
    void far *record;
    register int level;

    level = dungeon_level;
    record = manufacture_item(9, 6, -1, level, -1, -1);
    place_on_map(0, 0, record);
    record = manufacture_item(9, 6, -1, level, -1, -1);
    place_on_map(0, 0, record);
    record = manufacture_item(9, 5, -1, level, -1, -1);
    place_on_map(0, 0, record);
    record = manufacture_item(9, 5, -1, level, -1, -1);
    place_on_map(0, 0, record);
    return 0;
}
