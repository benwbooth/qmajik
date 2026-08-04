#include "gstate.h"
/* Terrain conversion and conditional cell population recovered from MAJIK.EXE. */

/* Eight-byte grid entry (recomp/NAMING.md); floor list and terrain word. */
struct terrain_cell {
    unsigned int item_group;    /* +0x00: indexes the floor list table at 0x4_0ACA */
    char creature_and_records[4];       /* +0x02 creature slot, +0x04 record slot */
    int terrain;                /* +0x06: the position's kind word */
};

typedef struct terrain_cell terrain_row[50];

/* Game-state block view (catalog 11); only the grid pointer is read. */
struct terrain_map_state {
    char before_grid[0x108];
    terrain_row far *cells;     /* +0x108 */
};

/* Item record view; only the kind/class bytes are compared. */
struct terrain_item {
    struct terrain_item far *next;      /* +0x00 */
    char record_middle[0x0e];   /* +0x04..+0x11: previous link, level, descriptor bytes, position, flags */
    unsigned char kind;         /* +0x12: kind within the class table (4 = door) */
    unsigned char item_class;   /* +0x13: which class table (9 = doors) */
};

extern unsigned char actor_detach_error;
#define shared_terrain_state \
    (*(struct terrain_map_state far *)QMAJIK_GAME_DATA_BASE)
#define terrain_item_groups \
    (*(struct terrain_item far * far * far *)&actor_detach_error)

/* Carve a doorway square (terrain 3 becomes plain 6, walls 8 are left
   alone) and usually furnish it with a door item (class 9, kind 4):
   levels past 40 skip it one time in five; below level 6 the door's
   property group is forced (15 in 20 group 0, else group 2). */
int populate_terrain_cell(int input_row, int input_column, int level)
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
            if (level <= 40 || random_below(20) >= 16) {
                item = terrain_item_groups[
                    shared_terrain_state.cells[row][column].item_group];
                while (item != 0) {
                    if (item->item_class == 9 && item->kind == 4)
                        return 0;
                    item = item->next;
                }

                if (level < 6) {
                    if (random_below(20) < 15)
                        item = create_generated_actor(9, 4, -1, level, -1, 0);
                    else
                        item = create_generated_actor(9, 4, -1, level, -1, 2);
                } else {
                    item = create_generated_actor(9, 4, -1, level, -1, -1);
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
