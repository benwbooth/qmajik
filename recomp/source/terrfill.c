#include "qapi.h"
#include "gstate.h"
/* Terrain conversion and conditional cell population recovered from MAJIK.EXE. */

extern unsigned char floor_list_table;
#define terrain_item_groups \
    (*(qmajik_item far * far * far *)&floor_list_table)

enum door_placement_rule {
    DOOR_ITEM_CLASS = 9,
    DOOR_ITEM_KIND = 4,
    GUARANTEED_DOOR_LEVEL_LIMIT = 40,
    DOOR_ROLL_FACES = 20,
    DOOR_PLACEMENT_THRESHOLD = 16,
    FIXED_PROPERTY_LEVEL_LIMIT = 6,
    COMMON_PROPERTY_THRESHOLD = 15,
    COMMON_DOOR_PROPERTY = 0,
    RARE_DOOR_PROPERTY = 2
};

/* Carve a doorway square (terrain 3 becomes plain 6, walls 8 are left
   alone) and usually furnish it with a door item (class 9, kind 4):
   deep levels skip it one time in five; on shallow levels the door's
   property group is forced to the common group three times in four. */
int place_door(int input_row, int input_column, int level)
{
    qmajik_item far *item;
    register int row;
    register int column;

    column = input_column;
    row = input_row;
    if (position_in_bounds(row, column) != 0) {
        if (shared_game_state.grid[row][column].terrain != QMAJIK_TERRAIN_WALL) {
            if (shared_game_state.grid[row][column].terrain == QMAJIK_TERRAIN_WALLED)
                shared_game_state.grid[row][column].terrain = QMAJIK_TERRAIN_PLAIN;
            if (level <= GUARANTEED_DOOR_LEVEL_LIMIT ||
                random_below(DOOR_ROLL_FACES) >= DOOR_PLACEMENT_THRESHOLD) {
                item = terrain_item_groups[
                    shared_game_state.grid[row][column].floor_list];
                while (item != 0) {
                    if (item->item_class == DOOR_ITEM_CLASS &&
                        item->kind == DOOR_ITEM_KIND)
                        return 0;
                    item = item->next;
                }

                if (level < FIXED_PROPERTY_LEVEL_LIMIT) {
                    if (random_below(DOOR_ROLL_FACES) < COMMON_PROPERTY_THRESHOLD)
                        item = manufacture_item(DOOR_ITEM_CLASS, DOOR_ITEM_KIND,
                                                QMAJIK_RANDOM_CHOICE, level,
                                                QMAJIK_RANDOM_CHOICE,
                                                COMMON_DOOR_PROPERTY);
                    else
                        item = manufacture_item(DOOR_ITEM_CLASS, DOOR_ITEM_KIND,
                                                QMAJIK_RANDOM_CHOICE, level,
                                                QMAJIK_RANDOM_CHOICE,
                                                RARE_DOOR_PROPERTY);
                } else {
                    item = manufacture_item(DOOR_ITEM_CLASS, DOOR_ITEM_KIND,
                                            QMAJIK_RANDOM_CHOICE, level,
                                            QMAJIK_RANDOM_CHOICE,
                                            QMAJIK_RANDOM_CHOICE);
                }
                if (item != 0)
                    place_on_map(row, column, item);
            }
        }
    }
    return 0;
}


#undef terrain_item_groups
