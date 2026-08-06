#ifndef QMAJIK_EFXCALL_H
#define QMAJIK_EFXCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the effect actions Turbo C translation unit. */
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int action_t_for_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int action_w_for_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int activate_special_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int add_actor_to_cell();
int add_high_level_value();
int add_low_level_value();
int adjust_scrolling_view();
qmajik_effect_record far * allocate_pool_record();
int any_effect_handles();
int apply_conditional_damage();
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int apply_effect_if_type_matches();
int apply_guarded_effect();
int apply_light();
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int apply_poison();
QMAJIK_RECORD_DELTA_RETURN apply_record_delta QMAJIK_CALL_PARAMS((qmajik_actor far *from, qmajik_actor far *to));
int apply_two_operations();
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int blink_map_position(unsigned char character, register int row, register int column);
int can_see_coordinate();
int cast_spell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int cell_accepts_object();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int change_focus_glyph_a();
int change_focus_glyph_b();
int change_focus_glyph_v();
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clear_blindness_status();
int collect_party();
int create_actor_attachment QMAJIK_CALL_PARAMS((qmajik_actor far *actor, int kind));
int create_actor_position_record();
int create_actor_touch_effect();
qmajik_actor far *create_creature(int kind_index, int variant, int form, int level);
int create_curse_effects();
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int create_record_effect();
int cure_poison();
char far * describe_related_owner();
void far * destroy_actor();
int detach_actor_from_cell();
int detach_and_free_effect();
int detach_and_free_object_run();
int detach_party_for_transit QMAJIK_CALL_PARAMS((void));
int direction_from_delta();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int dispatch_item_action(char far *actor, char far *item);
int drain_aura_bearer();
int drain_experience_level();
int draw_dungeon_level_heading();
int draw_experience QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int draw_game_text(int color, char far *text);
int draw_level QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int effective_seeing();
qmajik_item far *exchange_object QMAJIK_CALL_PARAMS((qmajik_actor far *source, qmajik_actor far *recipient));
int execute_cell_position_callbacks();
int find_open_position();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int free_record_chain();
int get_item_from_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int insert_node_after();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
void far * make_record();
qmajik_item far * manufacture_item();
unsigned int map_cell_glyph();
int mix_carried_potions();
int move_actor_direction();
int npc_seek_wander_tick();
int object_ai_turn();
void out_of_memory_exit QMAJIK_CALL_PARAMS((void));
int pace_after_effects();
int pick_map_target();
int place_cell_payload(int row, int column, void far *payload);
int place_on_map();
int play_sound_effect();
int populate_actors(int kind, int variant, int strength, int requested, int row_argument, int column_argument);
int position_is_in_view();
qmajik_effect_record far *prepend_contents_record QMAJIK_CALL_PARAMS((qmajik_effect_container far *owner, int kind, int strength, int magnitude, int tag, int handler));
qmajik_effect_record far * prepend_effect_record();
int random_below();
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
char far *read_text_input QMAJIK_CALL_PARAMS((char far *text));
int record_is_in_view();
void redraw_current_game_screen(void);
int redraw_map_viewport();
int refresh_actor_view_edges();
int refresh_creature_panel();
int release_bound_actor();
void far * remove_actor_record();
int remove_item_curse();
int replant_party();
int resolve_actor_attack();
int run_tag_items();
int select_mode_six_and_show_text();
int set_record_state();
int show_if_selected_record();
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
int summon_monster_by_name();
int tame_monster();
int tamed_follower_turn();
int teleport_actor();
int teleport_group_action();
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int total_actor_effect();
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int unlink_actor_node();
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_actor_rest();
int write_message_line(char far *text);
int yell_at_tamed_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int __abs__(int operand);
void apply_type_matched_effect();
long atol();
int cleardevice();
long clock();
void closegraph();
void far * create_spawn_actor();
void delay();
void exit();
int getch();
int moveto();
void npc_seek_or_despawn();
int open();
void prepare_spawn_coordinates();
int printf();
int putimage();
int read();
void release_strayed_follower();
void restorecrtmode();
void sound();
int sprintf(char far *destination, const char far *format, ...);

#endif
