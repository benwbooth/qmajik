#ifndef QMAJIK_STACALL_H
#define QMAJIK_STACALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the status-effect records Turbo C translation unit. */
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int add_cell_light(qmajik_pool_record far *source, int row, int column);
int add_high_level_value(void far *candidate,
                         qmajik_pool_record far *record, int running_total);
int add_low_level_value(void far *candidate,
                        qmajik_pool_record far *record, int running_total);
int add_node_chain_to_cell();
int adjust_scrolling_view(int row, int column, register int direction, register int margin, unsigned char display_style);
qmajik_effect_record far * allocate_pool_record();
int apply_action_at_position(qmajik_item far *position, qmajik_effect_record far *source);
int apply_actor_curse();
int apply_actor_linked_effects();
int apply_blessing();
int apply_cell_silence(qmajik_effect_record far *source,
                       int row, int column);
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int apply_definition_spell();
int apply_effect_at_compact_position();
int apply_fear();
int apply_fleeing_if_vulnerable();
int apply_guarded_effect();
int apply_healing_or_pain();
int apply_light();
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int apply_poison();
int apply_poison_damage(qmajik_actor far *owner, qmajik_effect_record far *source);
int apply_pool_immersion();
int apply_protection();
int apply_random_intoxication();
int apply_rank_gated_focus_link();
int apply_record_delta(qmajik_actor far *from, qmajik_actor far *to);
int apply_scaled_effect_one(qmajik_effect_record far *source,
                            int row, int column);
int apply_scaled_effect_two(qmajik_effect_record far *source,
                            int row, int column);
int apply_two_operations();
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int blink_map_position(unsigned char character, register int row, register int column);
int can_see_coordinate();
int cell_accepts_object();
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int count_adjacent_kind_two QMAJIK_CALL_PARAMS((int row, int column));
int count_effect_amount();
int create_directional_fear_action QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_effect_record far *source));
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int create_map_field(qmajik_pool_record far *source, int row, int column);
int create_poison_effects();
int create_record_effect();
int create_sensitivity();
int cure_poison();
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
char far * describe_related_owner();
void far * destroy_actor();
int detach_actor_from_cell();
int detach_and_free_effect();
int detach_and_free_object_run();
int detach_object_chain();
int direction_from_delta();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int dispatch_item_action(qmajik_actor far *actor,
                         qmajik_pool_record far *item);
int drain_positioned_actor();
int draw_game_text(int color, char far *text);
int draw_hit_points();
int effect_resistance_succeeds QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int effective_seeing();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
qmajik_actor far * find_visible_actor();
int finish_item_poisoning();
char far * format_item_display_name();
int handle_resistance_message QMAJIK_CALL_PARAMS((qmajik_actor far *actor, char far *effect_message));
int has_four_kind_transitions QMAJIK_CALL_PARAMS((int row, int column));
int insert_node_after();
void far * make_record();
qmajik_item far * manufacture_item();
unsigned int map_cell_glyph();
int mark_square(int row, int column, int ignored_level);
int noticing_roll QMAJIK_CALL_PARAMS((int row, int column));
int object_attempt_step();
int object_confusion_effect_tick();
void out_of_memory_exit QMAJIK_CALL_PARAMS((void));
int pace_after_effects();
int phase_actor_away();
int pick_map_target();
int place_cell_payload(int row, int column, qmajik_actor far *payload);
int place_on_map();
int play_alternating_tones();
int play_sound_effect();
int play_tone_sweep();
unsigned int pointer_flag_mask QMAJIK_CALL_PARAMS((qmajik_event_record far *record));
int poison_item();
int position_in_bounds();
int position_is_in_view();
int possibly_escape_charm();
int prepend_effect_node QMAJIK_CALL_PARAMS((qmajik_actor far *owner, qmajik_pool_record far *effect));
qmajik_effect_record far * prepend_effect_record();
int process_flinch();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
unsigned int read_key_code();
int record_is_in_view();
int record_value_plus(int candidate_offset, int candidate_segment,
                      qmajik_pool_record far *record, int amount);
int reduce_fear();
int refresh_actor_view_edges();
int refresh_creature_panel();
int regenerate_focus_actor();
int relocate_actor();
int relocate_feature_distant();
int remove_spirit();
int report_lingering_status();
int report_visible_effect();
int resist_fear QMAJIK_CALL_PARAMS((qmajik_actor far *actor, int modifier));
int restore_actor_resources();
int roll_dice_total();
int run_leaving_handlers QMAJIK_CALL_PARAMS((qmajik_effect_record far *owner, qmajik_effect_record far *record));
int run_tag_items();
int select_mode_six_and_show_text();
int set_record_state();
int show_if_selected_record();
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
#include "legstr.h"
#include "leglen.h"
int subtract_cell_light(qmajik_pool_record far *source,
                        int row, int column);
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int total_actor_effect();
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int unlink_and_recycle_record(qmajik_pool_record far *record);
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_actor_fleeing();
int update_actor_rest();
int update_paralyzed_actor();
int write_message_line(char far *text);
int abs();
int actor_resists_effect();
void far * allocate_generated_field();
void blink_blessing_position();
int cleardevice();
void closegraph();
void far * create_blessing_effect();
void far * create_curseapp_record();
void far * create_effect_record();
void far * create_light_record();
void far * create_protection_record();
void delay();
void exit();
int handle_spoken_command();
void link_blessing_effects();
void link_curseapp_records();
void link_effect_records();
void link_generated_fields();
void link_light_records();
void link_protection_records();
void mark_curseapp_position();
void mark_protection_position();
int moveto();
void nosound();
int open();
int place_map_glyph();
int printf();
int putimage();
int read();
void restorecrtmode();
void sound();
int sprintf(char far *destination, const char far *format, ...);
void start_actor_fleeing();

#endif
