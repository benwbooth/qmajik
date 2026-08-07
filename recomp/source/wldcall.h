#ifndef QMAJIK_WLDCALL_H
#define QMAJIK_WLDCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the world data and item definitions Turbo C translation unit. */
int activate_special_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
qmajik_item far *allocate_item_record QMAJIK_CALL_PARAMS((void));
qmajik_effect_record far * allocate_pool_record();
int apply_material_reaction QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *source, int amount));
int apply_poison();
int attach_generation_record(qmajik_generation_record far * far *head,
                             qmajik_generation_record far *record,
                             unsigned int flags);
QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect(
    qmajik_item far *item, int kind, int strength, int magnitude,
    int tag, int handler);
int can_see_coordinate();
int check_gem_win_condition(qmajik_actor far *unused_actor, qmajik_item far *item);
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_bytes(char far *where, int count);
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int count_entries_within_rank(qmajik_item_variant far *descriptors,
                              int level, int maximum);
int count_groups_within_rank(qmajik_item_variant far *descriptor,
                             int maximum_level);
int count_paired_entries(qmajik_item_variant far *descriptor,
                         int generation_level);
int count_table_entries(int item_class);
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
char far * describe_related_owner();
int drop_hoard(int item_class, int count, int row, int column);
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
char far *format_corpse_name(qmajik_item far *unused_item, qmajik_pool_record far *record);
char far * format_item_display_name();
int free_record_chain();
int insert_node_after();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
void far * make_record();
qmajik_item far *manufacture_item(int item_class, int kind,
                                  int variant, int level,
                                  int enchantment, int property_group);
qmajik_item far *manufacture_spell_library(unsigned int traditions,
                                            int requested_levels);
unsigned int map_cell_glyph(int row, int column);
int mark_square(int row, int column, int ignored_level);
int no_op_item_factory_callback(int callback_context);
int place_door(int row, int column, int level);
int place_on_map();
int play_alternating_tones();
int play_tone_sweep();
unsigned int pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int populate_generated_items(int level);
int position_in_bounds();
int position_of_group(qmajik_item_variant far *descriptor,
                      int wanted_group);
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int read_and_echo_key QMAJIK_CALL_PARAMS((void));
int record_value_plus();
int roll_dice_total();
#include "legstr.h"
#include "leglen.h"
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int unlink_and_recycle_record(qmajik_pool_record far *record);
int write_message_line(char far *text);
unsigned long create_generation_record();
void far * create_random_record();
void delay();
void display_message();
char far *itoa(int value, char far *text, int radix);
void nosound();
void place_random_record();
int read();
int record_count_for_kind();
void sound();
int sprintf(char far *destination, const char far *format, ...);

#endif
