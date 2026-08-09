#include "gstate.h"
#include "celldata.h"

int mark_square(int row, int column, int ignored_level);
int matching_cell_near_step(int row, int column, qmajik_direction direction,
                            int kind);
int clear_square_list_tables(void);
int unlink_cell_link(qmajik_effect_record *record, int row, int column);

qmajik_game_state_record shared_game_state;

static qmajik_map_grid_row grid[QMAJIK_MAP_ROWS];
static qmajik_display_grid_row screen_cells[QMAJIK_MAP_ROWS];
static qmajik_effect_record *effect_lists[QMAJIK_RECORD_LIST_TABLE_CAPACITY];
static qmajik_item *item_lists[QMAJIK_FLOOR_LIST_TABLE_CAPACITY];
static qmajik_actor *actor_lists[QMAJIK_CREATURE_LIST_TABLE_CAPACITY];

qmajik_host_int main(void)
{
    qmajik_effect_record first = {0};
    qmajik_effect_record follower = {0};
    qmajik_effect_record after = {0};

    shared_game_state.grid = grid;
    shared_game_state.screen_cells = screen_cells;
    shared_game_state.column_steps[QMAJIK_DIRECTION_EAST] = 0;
    shared_game_state.row_steps[QMAJIK_DIRECTION_EAST] = 1;
    shared_game_state.column_steps[QMAJIK_DIRECTION_NORTHWEST] = -1;
    shared_game_state.row_steps[QMAJIK_DIRECTION_NORTHWEST] = -1;
    cell_record_lists.effects = effect_lists;
    floor_item_lists = item_lists;
    cell_actor_lists = actor_lists;

    mark_square(4, 5, 73);
    if (grid[4].cells[5].terrain != QMAJIK_TERRAIN_OCCUPIED)
        return 1;

    grid[12].cells[9].terrain = 17;
    if (!matching_cell_near_step(10, 10, QMAJIK_DIRECTION_EAST, 17))
        return 2;
    if (matching_cell_near_step(10, 10, QMAJIK_DIRECTION_WEST, 17))
        return 3;
    grid[9].cells[8].terrain = QMAJIK_TERRAIN_WALL;
    if (!matching_cell_near_step(10, 10, QMAJIK_DIRECTION_NORTHWEST, 23))
        return 4;

    effect_lists[2] = &first;
    item_lists[3] = (qmajik_item *)&first;
    actor_lists[4] = (qmajik_actor *)&first;
    clear_square_list_tables();
    if (effect_lists[2] != 0 || item_lists[3] != 0 || actor_lists[4] != 0)
        return 5;

    first.flags = QMAJIK_RECORD_RUN_CONTINUES;
    first.next = &follower;
    follower.previous = &first;
    follower.next = &after;
    after.previous = &follower;
    effect_lists[1] = &first;
    grid[6].cells[7].record_list = 1;
    unlink_cell_link(&first, 6, 7);
    if (effect_lists[1] != &after || after.previous != 0 ||
        first.previous != 0 || follower.next != 0)
        return 6;
    return 0;
}
