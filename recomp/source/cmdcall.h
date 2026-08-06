#ifndef QMAJIK_CMDCALL_H
#define QMAJIK_CMDCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the player commands Turbo C translation unit. */
int action_n_name_item();
int action_n_name_monster();
int actor_weight();
int add_high_level_value();
int add_low_level_value();
int add_text_list_entry(void far *object, char far *suffix);
int adjust_scrolling_view(int row, int column, register int direction, register int margin, unsigned char display_style);
qmajik_event_record far * allocate_event_record();
int any_effect_handles();
int apply_definition_effect();
int apply_entity_pending_command();
int apply_material_reaction QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *source, int amount));
int apply_mode_four_action QMAJIK_CALL_PARAMS((void far *owner, qmajik_item far *position));
int attach_generation_record();
int bash_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int blink_visible_target QMAJIK_CALL_PARAMS((qmajik_actor far *context));
int can_see_coordinate();
int cast_spell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int choose_actor_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clear_bytes();
int clear_message_area();
int clear_screen_entries();
void far * clone_object_record();
int close_special_object();
int count_link_groups QMAJIK_CALL_PARAMS((qmajik_item far *record));
int create_actor_attachment QMAJIK_CALL_PARAMS((qmajik_actor far *actor, int kind));
char far * describe_related_owner();
void far * destroy_actor();
int detach_and_free_effect();
int detach_and_free_object_run();
int detach_object_chain();
int direction_from_delta();
int disarm_trap QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int dispatch_item_action(char far *actor, char far *item);
int draw_actor_inventory();
int eat_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int effective_seeing();
int examine_map_cell QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
qmajik_actor far * find_visible_actor();
char far * format_item_display_name();
int free_event QMAJIK_CALL_PARAMS((qmajik_event_record far *record));
int free_record_chain();
int insert_inventory_chain();
int insert_node_after();
int intercept_damage_with_shield();
int jump_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int kick_direction QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_item far * list_pack_spellbooks();
qmajik_item far * list_spellbook_pages();
void far * make_record();
unsigned int map_cell_glyph();
int move_actor_along_line();
int name_target QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int noticing_roll QMAJIK_CALL_PARAMS((int row, int column));
void far * notify_matching_items();
int offset_position();
int open_locked_object();
int operate_adjacent_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int pace_after_effects();
int pick_map_target();
int pick_up_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int place_on_map();
int play_sound_effect();
int position_in_bounds();
qmajik_effect_record far *prepend_contents_record QMAJIK_CALL_PARAMS((qmajik_effect_container far *owner, int kind, int strength, int magnitude, int tag, int handler));
qmajik_effect_record far * prepend_effect_record();
int random_below();
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
char far *read_text_input QMAJIK_CALL_PARAMS((char far *text));
int refresh_actor_view_edges();
int refresh_creature_panel();
int release_item_chain();
void far * remove_actor_record();
int report_cell_group_failure(char far *message);
int resolve_actor_attack();
int resolve_item_impact();
int resolve_record_position();
int roll_dice_total();
int run_tag_items();
int search_surroundings QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_pool_record far *select_ability_from_menu( char far *prompt, int show_details);
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
int set_record_state();
int show_if_selected_record();
int start_item_flight QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *item, register int target_row, register int target_column));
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
int throw_actor_item();
int total_actor_effect();
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int unlink_actor_node();
int unlink_node();
int update_active_record_value(qmajik_actor far *actor, void far *unused_context);
int update_actor_rest();
int walk_mutating_effects();
int write_message_line(char far *text);
int __abs__(int operand);
int abs();
long atol();
int close();
int getch();
void gotoxy();
int open();
int read();
void sound();
int sprintf(char far *destination, const char far *format, ...);

#endif
