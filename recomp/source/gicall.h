#ifndef QMAJIK_GICALL_H
#define QMAJIK_GICALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the game initialization Turbo C translation unit. */
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int adjust_scrolling_view(int row, int column, register int direction, register int margin, unsigned char display_style);
qmajik_event_record far * allocate_event_record();
void far * allocate_from_pool();
qmajik_effect_record far * allocate_pool_record();
int any_effect_handles();
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int apply_light();
int apply_two_operations();
int appraise_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int bash_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int can_see_coordinate();
int cast_spell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int cell_accepts_object();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int choose_actor_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int choose_direction_away QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_actor far *target));
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_message_area();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_terrain_grid();
int count_rank_entries_within QMAJIK_CALL_PARAMS((qmajik_item_variant far *record, int threshold, int maximum));
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int creature_turn();
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
char far * describe_related_owner();
int detach_and_free_effect();
int detach_and_free_object_run();
int direction_from_delta();
int disarm_trap QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int dispatch_deferred_events QMAJIK_CALL_PARAMS((int clock));
int draw_dungeon_level_heading();
int draw_game_text(int color, char far *text);
int draw_hit_points();
int draw_layered_viewport_border();
int draw_mana QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void draw_six_line_panel();
int draw_time(void);
int drop_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int eat_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int effective_seeing();
int enqueue_event();
int ensure_level_events QMAJIK_CALL_PARAMS((void));
int examine_map_cell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void far *find_item_by_variant QMAJIK_CALL_PARAMS((qmajik_item far *item, int variant));
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
qmajik_actor far * find_visible_actor();
int free_event QMAJIK_CALL_PARAMS((qmajik_event_record far *record));
int free_record_chain();
int generate_level_map QMAJIK_CALL_PARAMS((void));
int get_item_from_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int help_screen(void);
int initialize_alternate_text_layout QMAJIK_CALL_PARAMS((void));
int initialize_graphics_text_layout QMAJIK_CALL_PARAMS((void));
int initialize_level(int unused_level, int unused_entrance);
int invoke_item_or_ability QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int jump_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int kick_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int list_equipment QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int list_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int map_has_opposite_open_neighbors QMAJIK_CALL_PARAMS((int row, int column));
int map_neighborhood_is_walled QMAJIK_CALL_PARAMS((int row, int column));
int mark_square(int row, int column, int ignored_level);
int mark_terrain_grid();
int name_target QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int normalize_inner_map_state_eight QMAJIK_CALL_PARAMS((void));
int normalize_map_state_six QMAJIK_CALL_PARAMS((void));
int noticing_roll QMAJIK_CALL_PARAMS((int row, int column));
int object_ai_turn();
int object_attempt_step();
int offset_position();
int open_options_menu(void);
int operate_adjacent_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void out_of_memory_exit QMAJIK_CALL_PARAMS((void));
int pace_after_effects();
int parley_with_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int pick_up_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int play_alternating_tones();
int play_sound_effect();
int play_tone_sweep();
int player_input_loop();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int position_in_bounds();
int position_is_in_view();
int pray_or_sacrifice QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int prepare_direction QMAJIK_CALL_PARAMS((char far *actor, int scrambled));
int prepare_record QMAJIK_CALL_PARAMS((int far *record, int kind, int strength, int magnitude, int tag, int handler));
qmajik_effect_record far *prepend_contents_record QMAJIK_CALL_PARAMS((qmajik_effect_container far *owner, int kind, int strength, int magnitude, int tag, int handler));
qmajik_effect_record far * prepend_effect_record();
void prepend_owner_record QMAJIK_CALL_PARAMS((qmajik_pool_record far *owner, int kind, int strength, int magnitude, int tag, int handler));
int quaff_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
int read_scroll QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int record_is_in_view();
int record_value_plus();
int recycle_event();
int redraw_map_viewport();
int refresh_actor_view_edges();
int refresh_creature_panel();
int replant_party();
int report_cell_group_failure(char far *message);
int roll_dice_total();
int run_leaving_handlers QMAJIK_CALL_PARAMS((qmajik_effect_record far *owner, qmajik_effect_record far *record));
int run_phase_turns QMAJIK_CALL_PARAMS((int clock));
int run_tag_holder();
int run_tag_items();
int search_surroundings QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int select_mode_six_and_show_text();
int set_record_state();
int show_monster_status QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
int stow_held_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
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
int take_off_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int throw_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int unlink_actor_node();
int unlink_and_recycle_record(qmajik_pool_record far *record);
int update_actor_awareness QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int update_actor_directed_walk(qmajik_actor far *actor, qmajik_effect_record far *action);
int update_actor_rest();
int wait_for_continue_key QMAJIK_CALL_PARAMS((void));
int wear_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int write_message_line(char far *text);
int yell_at_tamed_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int zap_held_wand QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int __abs__(int operand);
int actor_is_animating();
void far * allocate_game_storage();
void far * allocate_owner_record();
void animate_targeting();
int apply_option_state();
int apply_runtime_mode();
int bioskey();
int clamp_view_x();
int clamp_view_y();
int clamp_viewport_column();
int clamp_viewport_row();
int classify_event_callback();
int cleardevice();
long clock();
void closegraph();
int configure_initial_level();
int create_initial_world();
void delay();
void exit();
void far *farmalloc(unsigned long bytes);
void finish_action_chain();
int finish_world_level();
void free_object_run();
void gameinit_out_of_memory();
int getgraphmode();
void initialize_actor_state();
int initialize_external_world();
int initialize_game_buffer();
void initialize_graphics_runtime();
int initialize_local_runtime();
int initialize_terminal_devices();
int initialize_terminal_resources();
int initialize_terminal_state();
int initialize_world_tables();
int moveto();
void nosound();
int printf();
int process_world_level();
int putimage();
int query_option_state();
int query_runtime_mode();
int rand();
int read();
void rebuild_removal_display();
void rectangle();
void redraw_view();
void restorecrtmode();
void sound();
void unlink_deferred_event();
int update_world_level();

#endif
