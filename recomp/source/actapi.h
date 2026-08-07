#ifndef QMAJIK_ACTAPI_H
#define QMAJIK_ACTAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for actors and actor behavior. */
char far * describe_related_owner();
char far *format_corpse_name(qmajik_item far *unused_item, qmajik_pool_record far *record);
int add_default_entry QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
int add_described_entry QMAJIK_CALL_PARAMS((qmajik_actor far *owner, qmajik_actor_grant far *descriptor, int magnitude));
int advance_actor_level QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int apply_all_related_records QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
int apply_random_focus_action();
int apply_source_focus_action();
int clear_node_marks QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int collect_filter_nodes QMAJIK_CALL_PARAMS((qmajik_effect_owner far *record, unsigned int mask));
int count_level_ids QMAJIK_CALL_PARAMS((struct id_container far *container, int level));
int count_rank_groups_within QMAJIK_CALL_PARAMS((struct grouped_sequence_record far *record, int maximum_level));
int count_templates_within_level QMAJIK_CALL_PARAMS((int group, int level));
int count_value_pairs QMAJIK_CALL_PARAMS((struct sequence_record far *record));
int create_chained_cell_entity QMAJIK_CALL_PARAMS((int row, int column));
int create_level_cell_entity QMAJIK_CALL_PARAMS((int row, int column));
int find_open_position();
int initialize_creature_extras();
int intelligence_shortfall_band QMAJIK_CALL_PARAMS((qmajik_actor far *creature));
int object_ai_turn();
int populate_actors(int kind, int variant, int strength, int requested, int row_argument, int column_argument);
int populate_level_actors QMAJIK_CALL_PARAMS((int depth, int reuse_one_random_kind));
int rank_group_offset QMAJIK_CALL_PARAMS((struct grouped_sequence_record far *record, int wanted_group));
int release_name_slots();
int remove_parley_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
int update_focused_actor();
int value_band QMAJIK_CALL_PARAMS((qmajik_actor far *record));
qmajik_actor far *create_creature(int kind_index, int variant, int form, int level);
qmajik_item far *find_random_nearby_object QMAJIK_CALL_PARAMS((int far *center_row, int far *center_column));
void far * destroy_actor();
void far *choose_related_record QMAJIK_CALL_PARAMS((qmajik_actor far *owner));

#endif
