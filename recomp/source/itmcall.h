#ifndef QMAJIK_ITMCALL_H
#define QMAJIK_ITMCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the item effects and hazards Turbo C translation unit. */
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int add_actor_to_cell();
int add_high_level_value();
int add_low_level_value();
int add_object_chain_to_cell();
int add_scaled_charge();
int add_text_list_entry(void far *object, char far *suffix);
int adjust_scrolling_view();
qmajik_effect_record far * allocate_pool_record();
int any_effect_handles();
int apply_actor_boost();
int apply_actor_effect();
int apply_bounded_area();
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int apply_definition_effect();
int apply_guarded_effect();
int apply_light();
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int apply_pit_trap();
int apply_poison();
int apply_position_damage();
int apply_potion_effect();
int apply_potion_to_held_item();
QMAJIK_RECORD_DELTA_RETURN apply_record_delta QMAJIK_CALL_PARAMS((qmajik_actor far *from, qmajik_actor far *to));
int apply_two_operations();
int apply_web_to_actor();
int attach_generation_record();
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int attack_speed_tier();
int can_see_coordinate();
int cell_accepts_object();
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_map_hazard();
int clear_message_area();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_screen_entries();
int consume_eligible_effect();
int count_effect_amount();
int count_rank_entries_within QMAJIK_CALL_PARAMS((qmajik_item_variant far *record, int threshold, int maximum));
int craft_item_attachment();
int create_actor_attachment QMAJIK_CALL_PARAMS((qmajik_actor far *actor, int kind));
qmajik_actor far *create_creature(int kind_index, int variant, int form, int level);
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int create_item_in_empty_cell();
int create_record_effect();
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
char far * describe_related_owner();
void far * destroy_actor();
int detach_actor_from_cell();
int detach_and_free_effect();
int detach_and_free_object_run();
int direction_from_delta();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int dispatch_item_action(char far *actor, char far *item);
int draw_game_text(int color, char far *text);
int draw_hit_points();
int effective_seeing();
int find_open_position();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int free_record_chain();
int identify_item_by_level();
int insert_node_after();
int intercept_damage_with_shield();
qmajik_item far * list_pack_spellbooks();
qmajik_item far * list_spellbook_pages();
void far * make_record();
qmajik_item far * manufacture_item();
unsigned int map_cell_glyph();
int mark_square(int row, int column, int ignored_level);
int mark_terrain_grid();
int mark_wall_cell();
int move_actor_along_line();
int object_attempt_step();
int offset_position();
void out_of_memory_exit QMAJIK_CALL_PARAMS((void));
int pace_after_effects();
int place_cell_payload(int row, int column, void far *payload);
int place_on_map();
int play_alternating_tones();
int play_sound_effect();
int play_tone_sweep();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int position_in_bounds();
int position_is_in_view();
qmajik_effect_record far * prepend_effect_record();
int process_charged_wand();
int projectile_fly_to_target();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int record_is_in_view();
int record_value_plus();
int refresh_actor_view_edges();
int release_item_chain();
void far * remove_actor_record();
int resolve_actor_attack();
int resolve_actor_cast();
int resolve_actor_collision();
int resolve_item_impact();
int resolve_strike_damage();
int reveal_hidden_hazard();
int roll_dice_total();
int run_tag_items();
int run_to_hit_handlers(void far *record, qmajik_item far *owner, int base_to_hit);
int scan_actor_cell_objects QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_pool_record far *select_ability_from_menu( char far *prompt, int show_details);
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
int select_mode_six_and_show_text();
int set_record_state();
int show_if_selected_record();
int spawn_random_single_record();
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
int split_source_records();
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
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int total_actor_effect();
int transfer_selected_item();
int trigger_cell_transition(long unused_transition_mode, int row, int column);
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int unlink_and_recycle_record(qmajik_pool_record far *record);
int unlink_inventory_node();
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_timed_effect();
int visible_actor_reaction();
int walk_mutating_effects();
int warn_about_fog();
int write_message_line(char far *text);
int __abs__(int operand);
int abs();
void apply_combat_record();
void attach_record_to_actor();
int cleardevice();
void closegraph();
void delay();
void exit();
void finish_special_line_actor();
int moveto();
void nosound();
int open();
int printf();
int putimage();
int rand();
int read();
void rectangle();
void restorecrtmode();
void sound();
int sprintf(char far *destination, const char far *format, ...);
int unlink_strike_item();

#endif
