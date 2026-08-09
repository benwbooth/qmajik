#include <stdlib.h>
#include <string.h>

#include "gstate.h"

int centred_roll(int base, int width);
int blast_circle(int center_row, int center_column);
int carve_random_map_rectangle(int center_row, int center_column);
int clear_all_cells(void);
int map_has_opposite_open_neighbors(int row, int column);
int normalize_inner_map_state_eight(void);
int normalize_map_state_six(void);
int position_in_bounds(int row, int column);
int prepare_record(qmajik_effect_record far *record, int kind, int strength,
                   int magnitude, int tag, int handler);
int random_below(int upper);
int wall_the_border(void);

qmajik_game_state_record shared_game_state;
static int host_random;
static int host_random_values[8];
static int host_random_count;
static int host_random_index;

qmajik_host_int qmajik_host_rand(void)
{
    int result;

    if (host_random_index < host_random_count)
        return host_random_values[host_random_index++];
    result = host_random;
    host_random += 137;
    return result;
}

static void set_host_random_values(int count)
{
    int index;

    host_random_count = count;
    host_random_index = 0;
    for (index = 0; index < count; ++index)
        host_random_values[index] = 0;
}

int mark_square(int row, int column, int ignored_level)
{
    (void)ignored_level;
    shared_game_state.grid[row].cells[column].terrain =
        QMAJIK_TERRAIN_OCCUPIED;
    return 0;
}

int set_square_kind(int row, int column, int terrain, int ignored_level)
{
    (void)ignored_level;
    shared_game_state.grid[row].cells[column].terrain = terrain;
    return 0;
}

int reset_square(int row, int column, int ignored_level)
{
    (void)ignored_level;
    if (shared_game_state.grid[row].cells[column].terrain !=
        QMAJIK_TERRAIN_OCCUPIED)
        shared_game_state.grid[row].cells[column].terrain =
            QMAJIK_TERRAIN_PLAIN;
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_map_grid_row grid[QMAJIK_MAP_ROWS];
    qmajik_effect_record record;
    qmajik_effect_record next;
    int row;
    int column;
    int draw;

    memset(&shared_game_state, 0, sizeof(shared_game_state));
    memset(grid, 0, sizeof(grid));
    memset(&record, 0, sizeof(record));
    memset(&next, 0, sizeof(next));
    shared_game_state.grid = grid;

    record.next = &next;
    record.previous = &next;
    record.flags = 9;
    if (prepare_record(&record, 71, 3, 12, 1043, 17) != 0 ||
        record.next != 0 || record.previous != 0 || record.flags != 9 ||
        record.kind != 71 || record.strength != 3 || record.magnitude != 12 ||
        record.tag != 1043 || record.handler != 17)
        return 1;

    if (!position_in_bounds(1, 1) || !position_in_bounds(98, 48) ||
        position_in_bounds(0, 1) || position_in_bounds(99, 48) ||
        position_in_bounds(98, 49))
        return 2;

    clear_all_cells();
    if (grid[50].cells[25].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 3;
    wall_the_border();
    if (grid[0].cells[25].terrain != QMAJIK_TERRAIN_WALL ||
        grid[50].cells[0].terrain != QMAJIK_TERRAIN_WALL ||
        grid[99].cells[25].terrain != QMAJIK_TERRAIN_WALL ||
        grid[50].cells[49].terrain != QMAJIK_TERRAIN_WALL ||
        grid[50].cells[25].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 4;

    for (row = 49; row <= 51; ++row)
        for (column = 24; column <= 26; ++column)
            grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
    if (!map_has_opposite_open_neighbors(50, 25))
        return 5;
    grid[49].cells[25].terrain = QMAJIK_TERRAIN_OCCUPIED;
    grid[50].cells[24].terrain = QMAJIK_TERRAIN_OCCUPIED;
    if (map_has_opposite_open_neighbors(50, 25))
        return 6;

    grid[10].cells[10].terrain = QMAJIK_TERRAIN_PLAIN;
    grid[11].cells[11].terrain = QMAJIK_TERRAIN_WALL;
    normalize_map_state_six();
    normalize_inner_map_state_eight();
    if (grid[10].cells[10].terrain != QMAJIK_TERRAIN_OCCUPIED ||
        grid[11].cells[11].terrain != QMAJIK_TERRAIN_WALLED ||
        grid[0].cells[25].terrain != QMAJIK_TERRAIN_WALL)
        return 7;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
    grid[50].cells[25].terrain = QMAJIK_TERRAIN_OCCUPIED;
    shared_game_state.dungeon_level = 0;
    set_host_random_values(5);
    if (!carve_random_map_rectangle(50, 25) ||
        grid[50].cells[25].terrain != QMAJIK_TERRAIN_OCCUPIED ||
        grid[48].cells[23].terrain != QMAJIK_TERRAIN_PLAIN ||
        grid[52].cells[27].terrain != QMAJIK_TERRAIN_PLAIN ||
        grid[47].cells[23].terrain != QMAJIK_TERRAIN_WALLED)
        return 8;

    for (row = 0; row < QMAJIK_MAP_ROWS; ++row)
        for (column = 0; column < QMAJIK_MAP_COLUMNS; ++column)
            grid[row].cells[column].terrain = QMAJIK_TERRAIN_WALLED;
    set_host_random_values(2);
    if (blast_circle(50, 25) ||
        grid[50].cells[25].terrain != QMAJIK_TERRAIN_WALL ||
        grid[54].cells[25].terrain != QMAJIK_TERRAIN_PLAIN ||
        grid[55].cells[25].terrain != QMAJIK_TERRAIN_WALLED)
        return 9;

    host_random_count = 0;
    host_random = 1234;
    draw = random_below(20);
    host_random = 1234;
    if (centred_roll(20, 20) != draw + 10)
        return 10;
    return 0;
}
