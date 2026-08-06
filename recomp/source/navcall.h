#ifndef QMAJIK_NAVCALL_H
#define QMAJIK_NAVCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the navigation and interaction Turbo C translation unit. */
int action_t_for_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int action_w_for_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int add_high_level_value();
int add_low_level_value();
int add_object_chain_to_cell();
qmajik_effect_record far * allocate_pool_record();
int any_effect_handles();
int apply_guarded_effect();
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int apply_pool_immersion();
QMAJIK_RECORD_DELTA_RETURN apply_record_delta QMAJIK_CALL_PARAMS((qmajik_actor far *from, qmajik_actor far *to));
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int blink_map_position(unsigned char character, register int row, register int column);
int blink_visible_target QMAJIK_CALL_PARAMS((qmajik_actor far *context));
int can_see_coordinate();
int cell_accepts_object();
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
void choose_retreat_direction();
int clear_node_marks QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int clear_screen_entries();
int clear_screen_rows QMAJIK_CALL_PARAMS((int rows));
int collect_filter_nodes QMAJIK_CALL_PARAMS((qmajik_effect_owner far *record, unsigned mask));
int confused_wander_or_pursue_tick();
int copy_visible_terrain QMAJIK_CALL_PARAMS((int width));
int count_rank_groups_within QMAJIK_CALL_PARAMS((struct grouped_sequence_record far *record, int maximum_level));
int count_value_pairs QMAJIK_CALL_PARAMS((struct sequence_record far *record));
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int create_record_effect();
char far * describe_related_owner();
void far * destroy_actor();
int detach_actor_from_cell();
int detach_and_free_effect();
int detach_selected_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *selected));
int direction_from_delta();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int dispatch_item_action(char far *actor, char far *item);
int draw_actor_inventory();
int draw_game_text(int color, char far *text);
int draw_hit_points();
int draw_mana QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int effective_seeing();
int find_free_equipment_slot();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int give_parley_change QMAJIK_CALL_PARAMS((struct change_actor far *actor, int amount));
int insert_inventory_chain();
int insert_node_after();
void far * make_record();
int move_actor_along_line();
int move_toward_linked_actor();
void far * notify_matching_items();
int object_attempt_step();
int offset_position();
int pace_after_effects();
int parley_spell_endowment QMAJIK_CALL_PARAMS((qmajik_actor far *teacher, qmajik_actor far *student, int level_difference));
int parley_with_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int pick_map_target();
int place_cell_payload(int row, int column, void far *payload);
int place_current_linked_target();
int place_on_map();
int play_sound_effect();
int possibly_land();
qmajik_effect_record far * prepend_effect_record();
int random_below();
int rank_group_offset QMAJIK_CALL_PARAMS((struct grouped_sequence_record far *record, int wanted_group));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
int redraw_screen_rows QMAJIK_CALL_PARAMS((int rows));
int refresh_actor_view_edges();
void far * remove_actor_record();
int remove_parley_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int resolve_actor_attack();
int resolve_actor_theft();
int run_tag_items();
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
int select_pin_anchor_slot();
int set_record_state();
int shopkeeper_track_customer();
int show_if_selected_record();
char far *show_random_rumor QMAJIK_CALL_PARAMS((void));
int show_splash_art QMAJIK_CALL_PARAMS((int picture));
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
int takeoff_selected_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *selected));
int total_actor_effect();
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int unlink_actor_node();
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_actor_jump();
int update_actor_rest();
int value_band QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int wake_on_noise();
int walk_mutating_effects();
int wear_selected_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *selected));
int write_message_line(char far *text);
int __abs__(int operand);
char far *itoa(int value, char far *text, int radix);
int moveto();
int read();
void repair_tracking_actor();
void sound();
int sprintf(char far *destination, const char far *format, ...);
int update_actor_state();

#endif
