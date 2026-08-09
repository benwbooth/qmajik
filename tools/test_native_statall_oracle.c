#include <string.h>

#include "celldata.h"
#include "gstate.h"

int effect_resistance_succeeds(qmajik_actor far *actor);
void far *make_record(int kind, int strength, int magnitude, int tag,
                      int handler);
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount);
int prepend_effect_node(qmajik_actor far *owner,
                        qmajik_pool_record far *effect);
int insert_node_after(qmajik_link_node far *position,
                      qmajik_link_node far *record);
int noticing_roll(int row, int column);

qmajik_game_state_record shared_game_state;
qmajik_item far * far *floor_item_lists;
qmajik_actor far * far *cell_actor_lists;
qmajik_cell_record_table cell_record_lists;

static qmajik_pool_record allocated_record;
static int random_result;

qmajik_pool_record far *allocate_pool_record(void)
{
    memset(&allocated_record, 0, sizeof(allocated_record));
    return &allocated_record;
}

qmajik_pool_record far *find_record_by_tag(qmajik_pool_record far *record,
                                           int tag)
{
    while (record != 0) {
        if (record->tag == tag)
            return record;
        record = record->next;
    }
    return 0;
}

int random_below(int upper)
{
    if (random_result < 1 || random_result > upper)
        return 1;
    return random_result;
}

int total_actor_effect(qmajik_actor far *actor, int tag, int base)
{
    if (actor == 0 || tag != QMAJIK_EFFECT_RESISTANCE_STAT)
        return -30000;
    return base + 5;
}

qmajik_host_int main(void)
{
    qmajik_map_grid_row grid[QMAJIK_MAP_ROWS];
    qmajik_pool_record far *cell_records[4];
    qmajik_actor actor;
    qmajik_actor_stats stats;
    qmajik_effect_record protection;
    qmajik_effect_record ignored;
    qmajik_effect_record touch;
    qmajik_effect_record old_head;
    qmajik_effect_record first;
    qmajik_effect_record inserted;
    qmajik_effect_record light;
    qmajik_pool_record far *made;

    memset(&shared_game_state, 0, sizeof(shared_game_state));
    memset(grid, 0, sizeof(grid));
    memset(cell_records, 0, sizeof(cell_records));
    memset(&actor, 0, sizeof(actor));
    memset(&stats, 0, sizeof(stats));
    memset(&protection, 0, sizeof(protection));
    memset(&ignored, 0, sizeof(ignored));
    memset(&touch, 0, sizeof(touch));
    memset(&old_head, 0, sizeof(old_head));
    memset(&first, 0, sizeof(first));
    memset(&inserted, 0, sizeof(inserted));
    memset(&light, 0, sizeof(light));
    shared_game_state.grid = grid;
    cell_record_lists.pool_records = cell_records;

    made = make_record(81, 2, -7, 1044, 139);
    if (made != &allocated_record || made->kind != 81 || made->strength != 2 ||
        made->magnitude != -7 || made->tag != 1044 || made->handler != 139 ||
        made->next != 0 || made->previous != 0)
        return 1;
    if (record_value_plus(11, 22, made, 12) != 5)
        return 2;

    actor.effects = &old_head;
    if (prepend_effect_node(&actor, &first) != 0 || actor.effects != &first ||
        first.previous != 0 || first.next != &old_head ||
        old_head.previous != &first)
        return 3;
    if (insert_node_after((qmajik_link_node far *)&first,
                          (qmajik_link_node far *)&inserted) != 0 ||
        first.next != &inserted || inserted.previous != &first ||
        inserted.next != &old_head || old_head.previous != &inserted)
        return 4;

    stats.base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] = 12;
    actor.stats = &stats;
    actor.effects = &protection;
    protection.tag = QMAJIK_TAG_EFFECT_PROTECTION;
    protection.magnitude = 10;
    protection.next = &ignored;
    ignored.tag = 999;
    ignored.magnitude = 1000;
    ignored.next = &touch;
    touch.tag = QMAJIK_TAG_TOUCH_RESISTANCE;
    touch.magnitude = 20;
    random_result = 46;
    if (effect_resistance_succeeds(&actor) != 1)
        return 5;
    random_result = 47;
    if (effect_resistance_succeeds(&actor) != 0)
        return 6;

    grid[20].cells[10].record_list = 2;
    cell_records[2] = &light;
    light.kind = QMAJIK_EFFECT_CELL_LIGHT;
    light.magnitude = -15;
    shared_game_state.dungeon_level = 6;
    if (noticing_roll(20, 10) != 85)
        return 7;
    shared_game_state.dungeon_level = 12;
    if (noticing_roll(20, 10) != 35)
        return 8;
    shared_game_state.dungeon_level = 20;
    if (noticing_roll(20, 10) != 10)
        return 9;
    return 0;
}
