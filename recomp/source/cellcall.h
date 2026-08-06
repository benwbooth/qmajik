#ifndef QMAJIK_CELLCALL_H
#define QMAJIK_CELLCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the map cells and spatial lists Turbo C translation unit. */
int add_actor_to_cell();
int add_node_chain_to_cell();
int add_object_chain_to_cell();
int any_effect_handles();
int can_see_coordinate();
int cell_accepts_object();
int cell_transmits_sight QMAJIK_CALL_PARAMS((int row, int column));
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_square_list_tables QMAJIK_CALL_PARAMS((void));
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
int detach_actor_from_cell();
int detach_object_chain();
int draw_game_text(int color, char far *text);
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
int find_visible_actor();
int free_record_chain();
unsigned int map_cell_glyph();
int mark_square(int row, int column, int ignored_level);
int matching_cell_near_step QMAJIK_CALL_PARAMS((register int row, register int column, qmajik_direction direction, int kind));
int place_cell_payload(int row, int column, void far *payload);
int place_on_map();
int play_alternating_tones();
int play_tone_sweep();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int position_in_bounds();
int position_is_in_view();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int record_value_plus();
int release_creature_record QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int release_item_chain();
int remove_cell_link QMAJIK_CALL_PARAMS((int row, int column, qmajik_effect_record far *record));
int remove_cell_object();
int remove_creature_at();
int remove_map_cell_link();
int report_cell_group_failure(char far *message);
int reset_square(int row, int column, int unused_level);
int roll_dice_total();
int run_tag_holder();
int run_tag_items();
int set_square_kind(int row, int column, int state, int unused_level);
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
int unlink_and_recycle_record(qmajik_pool_record far *record);
int unlink_cell_link();
int unlink_headed_node();
int add_cell_payload();
void add_object_to_cell();
void delay();
int moveto();
void nosound();
int open();
void prepare_cell_object();
int putimage();
int read();
void sound();

#endif
