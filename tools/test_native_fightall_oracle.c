#include <string.h>

#include "gstate.h"

int offset_position(int row, int column, int far *answer_row,
                    int far *answer_column, int distance, int direction);
int count_effect_amount(qmajik_actor far *actor, int kind);
int map_neighborhood_is_walled(int row, int column);
int prepend_effect_chain(qmajik_actor far *owner,
                         qmajik_pool_record far *chain);

qmajik_game_state_record shared_game_state;

qmajik_pool_record far *find_record_by_kind(qmajik_pool_record far *record,
                                             int kind)
{
    while (record != 0) {
        if (record->kind == kind)
            return record;
        record = record->next;
    }
    return 0;
}

qmajik_host_int main(void)
{
    qmajik_map_grid_row grid[QMAJIK_MAP_ROWS];
    qmajik_actor actor;
    qmajik_equipment_slots equipment;
    qmajik_item item;
    qmajik_effect_record innate;
    qmajik_effect_record equipped;
    qmajik_effect_record chain_first;
    qmajik_effect_record chain_second;
    qmajik_effect_record old_head;
    int row;
    int column;
    int row_index;
    int column_index;

    memset(&shared_game_state, 0, sizeof(shared_game_state));
    memset(grid, 0, sizeof(grid));
    memset(&actor, 0, sizeof(actor));
    memset(&equipment, 0, sizeof(equipment));
    memset(&item, 0, sizeof(item));
    memset(&innate, 0, sizeof(innate));
    memset(&equipped, 0, sizeof(equipped));
    memset(&chain_first, 0, sizeof(chain_first));
    memset(&chain_second, 0, sizeof(chain_second));
    memset(&old_head, 0, sizeof(old_head));
    shared_game_state.grid = grid;

    shared_game_state.column_steps[QMAJIK_DIRECTION_SOUTH] = 1;
    if (offset_position(10, 48, &row, &column, 1,
                        QMAJIK_DIRECTION_SOUTH) != 0 ||
        row != 48 || column != 49)
        return 1;
    shared_game_state.column_steps[QMAJIK_DIRECTION_NORTH] = -1;
    if (offset_position(10, 1, &row, &column, 1,
                        QMAJIK_DIRECTION_NORTH) != 0 ||
        row != 10 || column != 0)
        return 2;

    for (row_index = 49; row_index <= 51; ++row_index)
        for (column_index = 24; column_index <= 26; ++column_index)
            grid[row_index].cells[column_index].terrain = QMAJIK_TERRAIN_WALLED;
    if (map_neighborhood_is_walled(50, 25) != 1)
        return 3;
    grid[51].cells[26].terrain = QMAJIK_TERRAIN_WALL;
    if (map_neighborhood_is_walled(50, 25) != 0)
        return 4;

    innate.kind = 9;
    innate.magnitude = 45;
    equipped.kind = 9;
    equipped.magnitude = 30;
    item.effects = &equipped;
    equipment.items[0] = &item;
    equipment.items[1] = &item;
    actor.effects = &innate;
    actor.equipment_slots = &equipment;
    if (count_effect_amount(&actor, 9) != 100)
        return 5;

    chain_first.next = &chain_second;
    chain_second.previous = &chain_first;
    actor.effects = &old_head;
    if (prepend_effect_chain(&actor, &chain_first) != 0 ||
        actor.effects != &chain_first || chain_second.next != &old_head ||
        old_head.previous != &chain_second)
        return 6;
    return 0;
}
