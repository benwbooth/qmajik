#ifndef QMAJIK_TYPCALL_H
#define QMAJIK_TYPCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the master type dispatch Turbo C translation unit. */
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int add_cell_light();
int add_high_level_value();
int add_low_level_value();
int add_node_chain_to_cell();
int add_scaled_charge();
int add_text_list_entry(void far *object, char far *suffix);
int adjust_scrolling_view(int row, int column, register int direction, register int margin, unsigned char display_style);
int apply_action_at_position(qmajik_item far *position, qmajik_effect_record far *source);
int apply_actor_action();
int apply_actor_boost();
int apply_actor_curse();
int apply_actor_effect();
int apply_actor_effect_chain();
int apply_actor_impact();
int apply_actor_linked_effects();
int apply_actor_resource_drain();
int apply_age_displacement();
int apply_blessing();
int apply_bounded_area();
int apply_cell_silence();
int apply_conditional_damage();
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int apply_definition_effect();
int apply_definition_spell();
int apply_effect_at_actor_position();
int apply_effect_at_compact_position();
int apply_effect_if_type_matches();
int apply_entity_pending_command();
int apply_fear();
int apply_fleeing_if_vulnerable();
int apply_guarded_effect();
int apply_healing_or_pain();
int apply_light();
int apply_noxious_gas();
int apply_pair_at_actor_position(qmajik_actor far *actor, qmajik_effect_record far *source);
int apply_pair_at_compact_position(qmajik_item far *position, qmajik_effect_record far *source);
int apply_pit_trap();
int apply_poison();
int apply_poison_damage(qmajik_actor far *owner, qmajik_effect_record far *source);
int apply_pool_immersion();
int apply_positioned_chain();
int apply_potion_to_held_item();
int apply_probabilistic_actor_damage();
int apply_protection();
int apply_random_focus_action();
int apply_random_intoxication();
int apply_range_gated_effect();
int apply_rank_gated_focus_link();
int apply_scaled_effect_one();
int apply_scaled_effect_two();
int apply_source_focus_action();
int apply_two_operations();
int apply_visible_impact();
int apply_web_to_actor();
int attach_scheduled_item_effect();
int begin_actor_touch();
int can_see_coordinate();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int change_focus_glyph_a();
int change_focus_glyph_b();
int change_focus_glyph_v();
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
void choose_retreat_direction();
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_blindness_status();
int clear_bytes();
int clear_food_abuse();
int clear_map_hazard();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_screen_entries();
int confused_wander_or_pursue_tick();
int consume_eligible_effect();
int count_adjacent_kind_two QMAJIK_CALL_PARAMS((int row, int column));
int count_kind_entries QMAJIK_CALL_PARAMS((int group));
int count_level_ids QMAJIK_CALL_PARAMS((struct id_container far *container, int level));
int count_link_groups QMAJIK_CALL_PARAMS((qmajik_item far *record));
int count_table_entries();
int count_templates_within_level QMAJIK_CALL_PARAMS((int group, int level));
int craft_item_attachment();
int create_actor_position_record();
int create_actor_touch_effect();
int create_curse_effects();
int create_definition_field();
int create_item_in_empty_cell();
int create_map_field();
int create_poison_effects();
int create_record_effect();
int create_sensitivity();
int cure_poison();
int decay_position_record();
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
int deity_favor_tick();
int detach_and_free_effect();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int dispatch_item_action(char far *actor, char far *item);
int dispatch_kind_descriptor();
int drain_aura_bearer();
int drain_experience_level();
int drain_positioned_actor();
int draw_actor_inventory();
int draw_game_text(int color, char far *text);
int draw_game_text_at(int color, int x, int y, char far *text);
void draw_six_line_panel();
int effective_seeing();
int execute_cell_position_callbacks();
int execute_item_callbacks();
int execute_position_callbacks();
int execute_selected_action();
int feed_actor();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
int find_visible_actor();
int finish_item_poisoning();
int free_event QMAJIK_CALL_PARAMS((qmajik_event_record far *record));
int free_record_chain();
int generate_map_field();
int halve_target_record();
int has_four_kind_transitions QMAJIK_CALL_PARAMS((int row, int column));
int has_two_open_directions();
int hunger_progression_turn();
int identify_item_by_level();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
int keep_sight_line_current QMAJIK_CALL_PARAMS((int row, int column, int ring_row, int ring_column));
void far * make_record();
unsigned int map_cell_glyph();
int mark_line_path QMAJIK_CALL_PARAMS((int start_row, int start_column, int target_row, int target_column, int pass_kind_three));
int mark_square(int row, int column, int ignored_level);
int mark_wall_cell();
int mix_carried_potions();
int move_selected_object();
int move_toward_linked_actor();
int noticing_roll QMAJIK_CALL_PARAMS((int row, int column));
int npc_seek_wander_tick();
int object_attempt_step();
int object_confusion_effect_tick();
int object_tell_time_effect();
int pace_after_effects();
int phase_actor_away();
int play_alternating_tones();
int play_sound_effect();
int play_tone_sweep();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int poison_item();
int position_in_bounds();
int position_is_in_view();
int possibly_escape_charm();
int possibly_land();
int process_charged_wand();
int process_collision_effect();
int process_flinch();
int process_target_interaction();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int record_value_plus();
int reduce_fear();
int refresh_actor_view_edges();
int refresh_creature_panel();
int refresh_empty_mapchar();
int refresh_object_cell();
int refresh_object_glyph();
int regenerate_focus_actor();
int release_bound_actor();
int relocate_actor();
int relocate_feature_distant();
int remove_cell_link QMAJIK_CALL_PARAMS((int row, int column, qmajik_effect_record far *record));
int remove_item_curse();
int remove_spirit();
int report_cell_group_failure(char far *message);
int report_lingering_status();
int report_visible_effect();
int resolve_actor_cast();
int resolve_actor_theft();
int resolve_record_position();
int resolve_strike_damage();
int resolve_weapon_impact();
int restore_actor_resources();
int reveal_hidden_hazard();
int roll_dice_total();
int run_to_hit_handlers(void far *record, qmajik_item far *owner, int base_to_hit);
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
int select_mode_six_and_show_text();
int select_terrain_direction();
int set_record_state();
int shopkeeper_track_customer();
int show_closed_door_message();
int show_cursed_item_message(int unused_context, int unused_code);
int show_if_selected_record();
int show_rumor_event();
int show_triggered_trap_message();
int show_wall_collision_message(qmajik_actor far *unused_actor, long unused_movement_mode);
int spawn_random_single_record();
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
int split_source_records();
int spread_map_effect(qmajik_effect_record far *source, int row, int column);
int start_flying();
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
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strlen QMAJIK_CALL_PARAMS((char far *text));
#else
#ifdef __clang__
#include <string.h>
#else
unsigned int strlen(const char far *text);
#endif
#endif
int subtract_cell_light();
int summon_monster_by_name();
int tame_monster();
int tamed_follower_turn();
int teleport_actor();
int teleport_group_action();
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int throw_actor_item();
int total_actor_effect();
int trace_grid_effect();
int transfer_selected_item();
int trigger_cell_transition(long unused_transition_mode, int row, int column);
int unlink_and_recycle_record(qmajik_pool_record far *record);
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_actor_directed_walk(qmajik_actor far *actor, qmajik_effect_record far *action);
int update_actor_fleeing();
int update_actor_jump();
int update_actor_revival();
int update_actor_smoke_damage();
int update_actor_wandering();
int update_cell_record_amount();
int update_decaying_record();
int update_deity_prayer();
int update_focused_actor();
int update_map_display_cell();
int update_paralyzed_actor();
int update_timed_effect();
int visible_actor_reaction();
int wake_on_noise();
int walk_visible_coordinate_line();
int warn_about_fog();
int write_message_line(char far *text);
int __abs__(int operand);
int abs();
void apply_action_item();
void apply_area_cell();
long atol();
int cell_is_open();
int clamp_area_column();
int clamp_area_row();
int clamp_spread_column();
int clamp_spread_row();
int classify_direction_terrain();
void delay();
int direction_path_flag();
int direction_position_is_valid();
int getch();
int kbhit();
int moveto();
void nosound();
int open();
void prepare_area_boundary();
int putimage();
int read();
void refresh_line_actor_edges();
void refresh_map_edge();
void sound();
void trace_spread_edge();

#endif
