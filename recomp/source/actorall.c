/* Original actor creation, advancement, and population translation unit. */

#define QMAJIK_ACTOR_TRANSLATION_UNIT

#define map_cell description_map_cell
#define map_row description_map_row
#include "actdesc.c"
#undef description_buffer
#undef special_record_names
#undef current_actor
#undef map_grid
#undef secondary_actor
#undef map_row
#undef map_cell

#include "corpse.c"
#undef default_entry_value_0a
#undef default_entry_value_10
#undef kind_properties
#include "tablevel.c"
#include "findspot.c"

#define map_cell nearby_map_cell
#define map_row nearby_map_row
#include "findobj.c"
#undef object_table
#undef shared_map_state
#undef map_row
#undef map_cell

#define add_population_default add_default_entry
#include "populate.c"
#undef population_head
#undef population_clock
#undef reduced_population
#undef add_population_default

#define count_class_definitions count_level_items
#define count_class_forms count_level_ids
#define add_class_attribute add_described_entry
#include "classobj.c"
#undef current_generation_level
#undef add_class_attribute
#undef count_class_forms
#undef count_class_definitions
#include "advance.c"
#define refresh_death_actor advance_actor_level
#define death_actor_name describe_related_owner
#include "actdeath.c"
#undef death_message_buffer
#undef death_shared
#undef death_actor_name
#undef refresh_death_actor

#define effect_record purge_effect_record
#define carried_record purge_carried_record
#define actor_record purge_actor_record
#include "purgefx.c"
#undef effect_buffers
#undef actor_record
#undef carried_record
#undef effect_record

#define remove_actor_from_cell purge_actor_effect_95
#include "actrmv.c"
#undef actor_list
#undef remove_actor_from_cell

#define band_detail value_band_detail
#define band_record value_band_record
#define sequence_record value_sequence_record
#define grouped_sequence_record value_grouped_sequence_record
#define sequence_kind value_sequence_kind
#define marked_node value_marked_node
#define node_groups value_node_groups
#define filter_node value_filter_node
#define filter_record value_filter_record
#define filter_result value_filter_result
#define QMAJIK_SEGMENT 0x0f48
#define QMAJIK_PART 1
#include "puremore.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef filter_result
#undef filter_record
#undef filter_node
#undef node_groups
#undef marked_node
#undef sequence_kind
#undef grouped_sequence_record
#undef sequence_record
#undef band_record
#undef band_detail

#include "gapband.c"
#include "objai.c"
#undef ai_handlers
#undef ai_feature_groups
#undef ai_grid

#define band_detail filter_band_detail
#define band_record filter_band_record
#define sequence_record filter_sequence_record
#define grouped_sequence_record filter_grouped_sequence_record
#define sequence_kind filter_sequence_kind
#define marked_node filter_marked_node
#define node_groups filter_node_groups
#define filter_node collected_filter_node
#define filter_record collected_filter_record
#define filter_result collected_filter_result
#define QMAJIK_SEGMENT 0x0f48
#define QMAJIK_PART 2
#include "puremore.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#undef filter_result
#undef filter_record
#undef filter_node
#undef node_groups
#undef marked_node
#undef sequence_kind
#undef grouped_sequence_record
#undef sequence_record
#undef band_record
#undef band_detail

#define add_creature_definition_effect add_described_entry
#include "creafx.c"
#undef add_creature_definition_effect

#define map_cell entity_map_cell
#define map_row entity_map_row
#define allocate_entity create_class_object
#include "entities.c"
#undef middle_slots
#undef entity_state
#undef allocate_entity
#undef map_row
#undef map_cell

#define actor_record focus_actor_record
#include "focusact.c"
#undef focus_state
#undef actor_record

#define QMAJIK_SEGMENT 0x0f48
#define create_spawn_actor create_class_object
#define prepare_spawn_coordinates find_open_position
#include "spawnact.c"
#undef spawn_terrain_definitions
#undef spawn_shared
#undef prepare_spawn_coordinates
#undef create_spawn_actor
#undef QMAJIK_SEGMENT

#define actor_record update_actor_record
#define apply_update_values populate_actors
#include "focusup.c"
#undef shared_actor_state
#undef apply_update_values
#undef actor_record
