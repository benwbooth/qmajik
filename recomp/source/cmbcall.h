#ifndef QMAJIK_CMBCALL_H
#define QMAJIK_CMBCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the combat and collision Turbo C translation unit. */
int add_node_chain_to_cell();
qmajik_effect_record far * allocate_pool_record();
int apply_actor_impact();
int apply_actor_resource_drain();
int apply_age_displacement();
int apply_guarded_effect();
int apply_noxious_gas();
int apply_position_damage();
int apply_probabilistic_actor_damage();
int apply_range_gated_effect();
QMAJIK_RECORD_DELTA_RETURN apply_record_delta QMAJIK_CALL_PARAMS((qmajik_actor far *from, qmajik_actor far *to));
int apply_visible_impact();
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int attach_scheduled_item_effect();
int attack_speed_tier();
int blink_map_position(unsigned char character, register int row, register int column);
int can_see_coordinate();
int clear_bytes();
int clear_terrain_grid();
int count_effect_amount(qmajik_actor far *actor, int kind);
int create_definition_field(qmajik_effect_record far *source,
                            int row, int column);
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int create_record_effect();
int decay_creature_effect_magnitude QMAJIK_CALL_PARAMS((qmajik_actor far *owner, qmajik_effect_record far *node));
int decay_item_effect_magnitude QMAJIK_CALL_PARAMS((qmajik_item far *owner, qmajik_effect_record far *node));
int decay_position_record();
char far * describe_related_owner();
void far * destroy_actor();
int detach_and_free_effect();
int detach_and_free_object_run();
int detach_object_chain();
int direction_from_delta();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int dispatch_item_action(qmajik_actor far *actor,
                         qmajik_pool_record far *item);
int draw_game_text(int color, char far *text);
int draw_game_text_at(int color, int x, int y, char far *text);
int draw_hit_points();
int effective_seeing();
qmajik_item far *find_random_nearby_object QMAJIK_CALL_PARAMS((int far *center_row, int far *center_column));
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int free_record_chain();
int generate_map_field(qmajik_pool_record far *source, int row, int column);
int halve_target_record();
int insert_node_after();
void far * make_record();
unsigned int map_cell_glyph();
int map_has_opposite_open_neighbors QMAJIK_CALL_PARAMS((int row, int column));
int map_neighborhood_is_walled QMAJIK_CALL_PARAMS((int row, int column));
int mark_terrain_grid();
int melee_apply_hit_damage();
int move_actor_along_line();
int move_selected_object();
int normalize_inner_map_state_eight QMAJIK_CALL_PARAMS((void));
int normalize_map_state_six QMAJIK_CALL_PARAMS((void));
int object_attempt_step();
int offset_position(int row, int column, int far *answer_row,
                    int far *answer_column, int distance, int direction);
int pace_after_effects();
int place_current_linked_target();
int place_on_map();
int play_sound_effect();
int position_in_bounds();
int position_is_in_view();
int prepend_contents_chain QMAJIK_CALL_PARAMS((qmajik_item far *owner, qmajik_pool_record far *chain));
int prepend_effect_chain QMAJIK_CALL_PARAMS((qmajik_actor far *owner, qmajik_pool_record far *chain));
qmajik_effect_record far * prepend_effect_record();
int process_collision_effect();
int process_target_interaction();
int projectile_fly_to_target();
int random_below();
int recycle_event();
int refresh_actor_view_edges();
int refresh_empty_mapchar(int actor_context, int action_record_context,
                          int row, int column);
int refresh_object_cell(qmajik_pool_record far *actor, int row, int column);
int refresh_object_glyph(int actor_context, int action_record_context,
                         int row, int column);
int release_item_chain();
void far * remove_actor_record();
int resolve_actor_attack();
int resolve_actor_collision();
int resolve_record_position();
int resolve_weapon_impact();
int run_tag_holder();
int run_tag_items();
int set_record_state();
int start_item_flight QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *item, register int target_row, register int target_column));
#include "legstr.h"
qmajik_holder_record far * take_holder_of_record();
int total_actor_effect(qmajik_actor far *actor, int requested_tag,
                       int base_value);
int unlink_cell_link();
int unlink_inventory_node();
int update_actor_revival();
int update_actor_smoke_damage();
int update_decaying_record();
int update_map_display_cell(int actor_context, int action_record_context,
                            int row, int column);
int write_message_line(char far *text);
int age_resistance();
int calculate_impact_mitigation();
void choose_age_displacement();
int collision_underflow();
int create_move_effect();
void delay();
void destroy_impacted_source();
int effect_is_resisted();
int fling_actor_effect_total();
void handle_negative_source_value();
int mapchar_special_cell();
int move_actor_minimum_value();
int moveto();
int putimage();
int read();

#endif
