#ifndef QMAJIK_WLDCALL_H
#define QMAJIK_WLDCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the world data and item definitions Turbo C translation unit. */
int activate_special_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_item far *allocate_item_record QMAJIK_CALL_PARAMS((void));
qmajik_effect_record far * allocate_pool_record();
int apply_material_reaction QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *source, int amount));
int apply_poison();
int attach_generation_record();
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();
int can_see_coordinate();
int check_gem_win_condition();
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int count_entries_within_rank();
int count_groups_within_rank();
int count_paired_entries();
int count_table_entries();
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
char far * describe_related_owner();
int drop_hoard();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
char far *format_corpse_name(qmajik_item far *unused_item, qmajik_pool_record far *record);
char far * format_item_display_name();
int free_record_chain();
int insert_node_after();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
void far * make_record();
qmajik_item far * manufacture_item();
qmajik_item far * manufacture_spell_library();
unsigned int map_cell_glyph();
int mark_square(int row, int column, int ignored_level);
int no_op_item_factory_callback();
int place_door();
int place_on_map();
int play_alternating_tones();
int play_tone_sweep();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int populate_generated_items();
int position_in_bounds();
int position_of_group();
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
int record_value_plus();
int roll_dice_total();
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
int write_message_line(char far *text);
void delay();
char far *itoa(int value, char far *text, int radix);
void nosound();
int read();
void sound();
int sprintf(char far *destination, const char far *format, ...);

#endif
