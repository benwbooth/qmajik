#include "gstate.h"
/* Expanding random map-object search recovered from MAJIK.EXE. */

struct map_object {
    char unused;
};

struct map_cell {
    int object_index;
    char unused_02[6];
};

typedef struct map_cell map_row[50];

struct shared_map_state_record {
    char unused_0000[0x108];
    map_row far *map_cells;
};

extern unsigned char actor_detach_error;
#define shared_map_state \
    (*(struct shared_map_state_record far *)QMAJIK_GAME_DATA_BASE)
#define object_table \
    (*(struct map_object far * far * far *)&actor_detach_error)
extern int random_below(int limit);
extern int position_in_bounds(int row, int column);

struct map_object far *find_random_nearby_object(int far *center_row,
                                                 int far *center_column)
{
    int selected_column;
    int attempts;
    struct map_object far *result;
    register int radius;
    register int selected_row;

    result = 0;
    radius = 2;

    do {
        selected_row = radius - random_below(radius * 2 - 1) + *center_row;
        selected_column = radius - random_below(radius * 2 - 1) +
                          *center_column;
    } while (position_in_bounds(selected_row, selected_column) == 0);

    goto reset_attempts;

retry_check:
    if (attempts >= 16)
        goto grow_radius;

retry_position:
    selected_row = radius - random_below(radius * 2 - 1) + *center_row;
    selected_column = radius - random_below(radius * 2 - 1) +
                      *center_column;
    if (position_in_bounds(selected_row, selected_column) == 0)
        goto retry_position;
    attempts++;
    goto lookup_object;

grow_radius:
    radius += 2;

reset_attempts:
    attempts = 0;

lookup_object:
    if ((result = object_table[
             shared_map_state.map_cells[selected_row][selected_column]
                 .object_index]) != 0 ||
        radius >= 16) {
        if (result != 0)
            return result;
        return 0;
    }
    goto retry_check;
}
