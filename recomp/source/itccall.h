#ifndef QMAJIK_ITCCALL_H
#define QMAJIK_ITCCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the item commands and invocation Turbo C translation unit. */
int activate_special_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int actor_weight();
int add_object_chain_to_cell();
int add_text_list_entry(void far *object, char far *suffix);
void far * allocate_from_pool();
int appraise_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int blink_map_position(unsigned char character, register int row, register int column);
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_food_abuse();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_screen_entries();
int confused_wander_or_pursue_tick();
int count_record_chain QMAJIK_CALL_PARAMS((struct counted_record far *record));
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
void far * destroy_actor();
int detach_and_free_effect();
int direction_from_delta();
int draw_game_text(int color, char far *text);
int draw_game_text_at(int color, int x, int y, char far *text);
int draw_layered_viewport_border();
int feed_actor();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
int find_visible_actor();
char far * format_item_display_name();
int hunger_progression_turn();
int invoke_equipped_abilities QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int invoke_item_or_ability QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int mark_square(int row, int column, int ignored_level);
int move_toward_linked_actor();
void far * notify_matching_items();
int object_attempt_step();
int object_confusion_effect_tick();
int pace_after_effects();
int pick_map_target();
void far *pick_menu_object(char far *prompt);
int place_current_linked_target();
int play_alternating_tones();
int play_sound_effect();
int play_tone_sweep();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int position_in_bounds();
int position_is_in_view();
qmajik_effect_record far * prepend_effect_record();
int quaff_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
int record_value_plus();
int redraw_map_viewport();
int release_bound_actor();
int release_item_chain();
int report_cell_group_failure(char far *message);
int roll_dice_total();
int run_tag_items();
qmajik_pool_record far *select_ability_from_menu( char far *prompt, int show_details);
qmajik_item far *select_applicable_object QMAJIK_CALL_PARAMS(( qmajik_actor far *actor, int selection_kind));
void far *select_menu_list_record(char far *prompt, int open_full_page_immediately);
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
int unlink_actor_node();
int unlink_and_recycle_record(qmajik_pool_record far *record);
int update_actor_awareness QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int update_actor_rest();
int update_actor_wandering();
int write_message_line(char far *text);
int __abs__(int operand);
void append_text();
int bioskey();
int cleardevice();
void copy_text();
void delay();
void far *farmalloc(unsigned long bytes);
int moveto();
void nosound();
int open();
int putimage();
int read();
void sound();
int sprintf(char far *destination, const char far *format, ...);
void update_linked_actor_wandering();

#endif
