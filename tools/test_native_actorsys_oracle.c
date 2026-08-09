#include "gstate.h"
#include "bestdata.h"

int value_band(qmajik_actor *record);
int intelligence_shortfall_band(qmajik_actor *creature);
int count_templates_within_level(int group, int level);
int count_level_ids(qmajik_actor_template *container, int level);
int collect_filter_nodes(qmajik_actor *record, unsigned int mask);

qmajik_game_state_record shared_game_state;

qmajik_host_int main(void)
{
    qmajik_actor actor = {0};
    qmajik_actor quarry = {0};
    qmajik_actor_stats actor_stats = {0};
    qmajik_actor_stats quarry_stats = {0};
    qmajik_actor_template templates[3] = {{0}};
    qmajik_bestiary_name_index form_ids[3] = {1, 2, 0};
    qmajik_effect_record first = {0};
    qmajik_effect_record second = {0};
    qmajik_effect_record third = {0};

    actor.stats = &actor_stats;
    actor_stats.maximum_hit_points = 100;
    actor_stats.hit_points = 55;
    if (value_band(&actor) != 2)
        return 1;

    quarry.stats = &quarry_stats;
    actor.quarry = &quarry;
    actor_stats.base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] = 12;
    quarry_stats.base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] = 20;
    if (intelligence_shortfall_band(&actor) != 1)
        return 2;

    templates[0].attributes.base_level = 1;
    templates[1].attributes.base_level = 4;
    templates[2].attributes.base_level = 9;
    bestiary_data.species[0].variants = templates;
    bestiary_data.species[0].variant_count = 3;
    if (count_templates_within_level(0, 5) != 2)
        return 3;

    templates[0].form_name_indices = form_ids;
    bestiary_data.name_entries[1].rank = 2;
    bestiary_data.name_entries[2].rank = 5;
    if (count_level_ids(&templates[0], 4) != 1)
        return 4;

    first.kind = QMAJIK_MASTER_VARIANT_MARK | 5;
    first.strength = 5;
    first.next = &second;
    second.previous = &first;
    second.kind = 7;
    second.strength = 5;
    second.next = &third;
    third.previous = &second;
    third.kind = QMAJIK_MASTER_VARIANT_MARK | 8;
    third.strength = 4;
    actor.effects = &first;
    if (collect_filter_nodes(&actor, 1) != 1 ||
        bestiary_data.work_area.scratch.filter_results[0].node != &first ||
        bestiary_data.work_area.scratch.filter_results[1].node != 0)
        return 5;
    return 0;
}
