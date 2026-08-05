#ifndef QMAJIK_ACTAPI_H
#define QMAJIK_ACTAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for actors and actor behavior. */
char far * describe_related_owner();
char far * format_corpse_name();
int add_default_entry(qmajik_actor far *owner);
int add_described_entry(qmajik_actor far *owner, qmajik_actor_grant far *descriptor, int magnitude);
int advance_actor_level(qmajik_actor far *actor);
int apply_all_related_records(qmajik_actor far *owner);
int apply_random_focus_action();
int apply_source_focus_action();
int collect_filter_nodes(qmajik_effect_owner far *record, unsigned mask);
int count_kind_entries(int group);
int count_level_ids(struct id_container far *container, int level);
int count_rank_groups_within(struct grouped_sequence_record far *record, int maximum_level);
int count_templates_within_level(int group, int level);
int count_value_pairs(struct sequence_record far *record);
int create_chained_cell_entity(int row, int column);
int create_level_cell_entity(int row, int column);
int find_open_position();
int initialize_creature_extras();
int intelligence_shortfall_band(qmajik_actor far *creature);
int object_ai_turn();
int populate_actors();
int populate_level_actors(int depth, int reuse_one_random_kind);
int rank_group_offset(struct grouped_sequence_record far *record, int wanted_group);
int release_name_slots();
int remove_parley_actor(qmajik_actor far *actor);
int update_focused_actor();
int value_band(qmajik_actor far *record);
qmajik_actor far * create_creature();
qmajik_item far *find_random_nearby_object(int far *center_row, int far *center_column);
void far * destroy_actor();
void far *choose_related_record(qmajik_actor far *owner);

#endif
