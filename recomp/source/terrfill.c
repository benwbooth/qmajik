#include "gstate.h"
/* Terrain conversion and conditional cell population recovered from MAJIK.EXE. */

struct terrain_cell {
    unsigned int item_group;
    char unused_02[4];
    int terrain;
};

typedef struct terrain_cell terrain_row[50];

struct terrain_map_state {
    char unused_0000[0x108];
    terrain_row far *cells;
};

struct terrain_item {
    struct terrain_item far *next;
    char unused_04[0x0e];
    unsigned char subtype;
    unsigned char category;
};

extern unsigned char actor_detach_error;
#define shared_terrain_state \
    (*(struct terrain_map_state far *)QMAJIK_GAME_DATA_BASE)
#define terrain_item_groups \
    (*(struct terrain_item far * far * far *)&actor_detach_error)

int populate_terrain_cell(int input_row, int input_column, int value)
{
    struct terrain_item far *item;
    register int row;
    register int column;

    column = input_column;
    row = input_row;
    if (position_in_bounds(row, column) != 0) {
        if (shared_terrain_state.cells[row][column].terrain != 8) {
            if (shared_terrain_state.cells[row][column].terrain == 3)
                shared_terrain_state.cells[row][column].terrain = 6;
            if (value <= 40 || random_below(20) >= 16) {
                item = terrain_item_groups[
                    shared_terrain_state.cells[row][column].item_group];
                while (item != 0) {
                    if (item->category == 9 && item->subtype == 4)
                        return 0;
                    item = item->next;
                }

                if (value < 6) {
                    if (random_below(20) < 15)
                        item = create_generated_actor(9, 4, -1, value, -1, 0);
                    else
                        item = create_generated_actor(9, 4, -1, value, -1, 2);
                } else {
                    item = create_generated_actor(9, 4, -1, value, -1, -1);
                }
                if (item != 0)
                    place_map_object(row, column, item);
            }
        }
    }
    return 0;
}


#undef terrain_item_groups
#undef shared_terrain_state
