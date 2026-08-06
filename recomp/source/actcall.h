#ifndef QMAJIK_ACTCALL_H
#define QMAJIK_ACTCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the actors and actor behavior Turbo C translation unit. */
int add_default_entry QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
int add_described_entry QMAJIK_CALL_PARAMS((qmajik_actor far *owner, qmajik_actor_grant far *descriptor, int magnitude));
int add_object_chain_to_cell();
int advance_actor_level QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_actor far *allocate_creature_record QMAJIK_CALL_PARAMS((void));
void far * far * allocate_equipment_slots();
qmajik_effect_record far * allocate_pool_record();
int apply_all_related_records QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
int apply_random_focus_action();
int apply_source_focus_action();
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int can_see_coordinate();
int cell_accepts_object();
void far *choose_related_record QMAJIK_CALL_PARAMS((qmajik_actor far *owner));
int clear_bytes();
int clear_node_marks QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int collect_filter_nodes QMAJIK_CALL_PARAMS((qmajik_effect_owner far *record, unsigned mask));
int count_kind_entries QMAJIK_CALL_PARAMS((int group));
int count_level_ids QMAJIK_CALL_PARAMS((struct id_container far *container, int level));
int count_link_groups QMAJIK_CALL_PARAMS((qmajik_item far *record));
int count_rank_groups_within QMAJIK_CALL_PARAMS((struct grouped_sequence_record far *record, int maximum_level));
int count_templates_within_level QMAJIK_CALL_PARAMS((int group, int level));
int count_value_pairs QMAJIK_CALL_PARAMS((struct sequence_record far *record));
int create_chained_cell_entity QMAJIK_CALL_PARAMS((int row, int column));
qmajik_actor far *create_creature(int kind_index, int variant, int form, int level);
int create_level_cell_entity QMAJIK_CALL_PARAMS((int row, int column));
char far * describe_related_owner();
void far * destroy_actor();
int detach_and_free_effect();
int detach_and_free_object_run();
int detach_object_chain();
int draw_experience QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_level QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void draw_six_line_panel();
int drop_hoard();
int find_open_position();
qmajik_item far *find_random_nearby_object QMAJIK_CALL_PARAMS((int far *center_row, int far *center_column));
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
qmajik_actor far * find_visible_actor();
char far *format_corpse_name(qmajik_item far *unused_item, qmajik_pool_record far *record);
int initialize_creature_extras();
int insert_inventory_chain();
int intelligence_shortfall_band QMAJIK_CALL_PARAMS((qmajik_actor far *creature));
qmajik_item far * manufacture_item();
qmajik_item far * manufacture_spell_library();
int object_ai_turn();
int pace_after_effects();
int pick_map_target();
int place_cell_payload(int row, int column, void far *payload);
int place_on_map();
int play_sound_effect();
int populate_actors(int kind, int variant, int strength, int requested, int row_argument, int column_argument);
int populate_level_actors QMAJIK_CALL_PARAMS((int depth, int reuse_one_random_kind));
int position_in_bounds();
qmajik_effect_record far * prepend_effect_record();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int rank_group_offset QMAJIK_CALL_PARAMS((struct grouped_sequence_record far *record, int wanted_group));
unsigned read_key_code();
int refresh_creature_panel();
int release_name_slots();
int remove_creature_at();
int remove_parley_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int roll_dice_total();
int set_record_state();
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcat(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcat(char far *destination, const char far *source);
#endif
#endif
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcpy(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcpy(char far *destination, const char far *source);
#endif
#endif
int update_actor_awareness QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int update_actor_rest();
int update_focused_actor();
int value_band QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int write_message_line(char far *text);
int abs();
void add_class_attribute();
void add_creature_definition_effect();
void add_population_default();
void far * allocate_entity();
void apply_update_values();
long clock();
int count_class_definitions();
int count_class_forms();
void far * create_spawn_actor();
void far * death_actor_name();
void exit();
int open();
void prepare_spawn_coordinates();
int read();
void refresh_death_actor();
int remove_actor_from_cell();

#endif
