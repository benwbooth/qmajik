#ifndef QMAJIK_MNUCALL_H
#define QMAJIK_MNUCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the menus, inventory, and equipment Turbo C translation unit. */
int actor_weight();
int add_actor_to_cell();
int add_object_chain_to_cell();
int add_text_list_entry(void far *object, char far *suffix);
qmajik_item far *allocate_item_record QMAJIK_CALL_PARAMS((void));
qmajik_effect_record far * allocate_pool_record();
int any_effect_handles();
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int apply_record_at_encoded_position QMAJIK_CALL_PARAMS(( void far *record, qmajik_effect_record far *target_effect));
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int attack_speed_tier();
int cell_accepts_object();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int check_gem_win_condition();
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clear_screen_entries();
int clear_screen_rows QMAJIK_CALL_PARAMS((int rows));
void far * clone_object_record();
int copy_visible_terrain QMAJIK_CALL_PARAMS((int width));
int detach_actor_from_cell();
int detach_and_free_object_run();
int direction_from_delta();
int draw_actor_inventory();
int draw_dungeon_level_heading();
int draw_game_text(int color, char far *text);
int draw_layered_viewport_border();
int drop_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int effective_seeing();
int find_free_equipment_slot();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int free_record_chain();
int insert_inventory_chain();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
int items_do_not_stack QMAJIK_CALL_PARAMS((qmajik_item far *candidate, qmajik_item far *existing));
int list_equipment QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int list_pack QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int melee_apply_hit_damage();
int move_actor_direction();
int noticing_roll QMAJIK_CALL_PARAMS((int row, int column));
void far * notify_matching_items();
int npc_seek_wander_tick();
int object_attempt_step();
int pace_after_effects();
int pick_map_target();
int place_current_linked_target();
int place_on_map();
int play_sound_effect();
int random_below();
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
int read_scroll QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
char far *read_text_input QMAJIK_CALL_PARAMS((char far *text));
int redraw_map_viewport();
int redraw_screen_rows QMAJIK_CALL_PARAMS((int rows));
int refresh_actor_view_edges();
int refresh_creature_panel();
int release_bound_actor();
int release_item_chain();
int resolve_actor_attack();
int resolve_item_impact();
int resolve_record_position();
int run_tag_items();
int scan_actor_cell_objects QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_pool_record far *select_ability_from_menu( char far *prompt, int show_details);
void far *select_filtered_pack_item QMAJIK_CALL_PARAMS((qmajik_actor far *owner, register int category_filter));
void far * select_held_item_by_category();
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
int select_pin_anchor_slot();
int set_record_state();
int show_cursed_item_message(int unused_context, int unused_code);
int show_wall_collision_message(qmajik_actor far *unused_actor, long unused_movement_mode);
int start_item_flight QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *item, register int target_row, register int target_column));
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
int throw_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int total_actor_effect();
int trigger_cell_transition(long unused_transition_mode, int row, int column);
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int unlink_actor_node();
int unlink_and_recycle_record(qmajik_pool_record far *record);
int unlink_fastened_item_run QMAJIK_CALL_PARAMS((qmajik_item far *first_item));
int unlink_headed_node();
int unlink_node();
int update_actor_rest();
int walk_mutating_effects();
int wear_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int write_message_line(char far *text);
int zap_held_wand QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int __abs__(int operand);
long atol();
void begin_menu_page();
void begin_selection_page();
void clear_item_notification_context();
void draw_inventory_item();
void far * finish_item_notifications();
void finish_menu_list();
void finish_selection_page();
void free_object_run();
int inventory_items_match();
int moveto();
void notify_item();
void npc_seek_or_despawn();
int open();
void prepare_menu_list();
void prepare_selection_page();
void process_stage_five();
void process_stage_four();
void process_stage_one();
void process_stage_three();
void process_stage_two();
int putimage();
int read();
void setgraphmode();
void settextjustify();
void settextstyle();
void setusercharsize();
void sound();
int sprintf(char far *destination, const char far *format, ...);

#endif
