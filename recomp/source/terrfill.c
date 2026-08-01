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

extern struct terrain_map_state shared_terrain_state;
extern struct terrain_item far * far *terrain_item_groups;
extern int terrain_position_is_valid(int row, int column);
extern int random_terrain_below(int limit);
extern struct terrain_item far *create_terrain_item(
    int category, int subtype, int negative_one, int value,
    int second_negative_one, int appearance);
extern void place_terrain_item(int row, int column,
                               struct terrain_item far *item);

int populate_terrain_cell(int input_row, int input_column, int value)
{
    struct terrain_item far *item;
    register int row;
    register int column;

    column = input_column;
    row = input_row;
    if (terrain_position_is_valid(row, column) != 0) {
        if (shared_terrain_state.cells[row][column].terrain != 8) {
            if (shared_terrain_state.cells[row][column].terrain == 3)
                shared_terrain_state.cells[row][column].terrain = 6;
            if (value <= 40 || random_terrain_below(20) >= 16) {
                item = terrain_item_groups[
                    shared_terrain_state.cells[row][column].item_group];
                while (item != 0) {
                    if (item->category == 9 && item->subtype == 4)
                        return 0;
                    item = item->next;
                }

                if (value < 6) {
                    if (random_terrain_below(20) < 15)
                        item = create_terrain_item(9, 4, -1, value, -1, 0);
                    else
                        item = create_terrain_item(9, 4, -1, value, -1, 2);
                } else {
                    item = create_terrain_item(9, 4, -1, value, -1, -1);
                }
                if (item != 0)
                    place_terrain_item(row, column, item);
            }
        }
    }
    return 0;
}
