#ifndef QMAJIK_PRLCALL_H
#define QMAJIK_PRLCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the parley and exchange Turbo C translation unit. */
int allocate_shared_far_buffer QMAJIK_CALL_PARAMS((void));
int any_effect_handles();
unsigned long appraise_item QMAJIK_CALL_PARAMS(( qmajik_actor far *actor, qmajik_item far *object));
int attack_speed_tier();
int cell_accepts_object();
void far * clone_object_record();
int collect_party();
char far * describe_related_owner();
int detach_actor_from_cell();
int detach_party_for_transit QMAJIK_CALL_PARAMS((void));
int effective_seeing();
qmajik_item far *exchange_object QMAJIK_CALL_PARAMS((qmajik_actor far *source, qmajik_actor far *recipient));
int find_name_template_by_letter QMAJIK_CALL_PARAMS((char command));
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
int find_visible_actor();
char far * format_item_display_name();
int gather_square_records(qmajik_holder_record far * far *holder_head, qmajik_holder_record far * far *output, qmajik_actor far *owner);
int give_parley_change QMAJIK_CALL_PARAMS((struct change_actor far *actor, int amount));
int insert_inventory_chain();
qmajik_item far * manufacture_item();
int pace_after_effects();
int pad_line_to_forty QMAJIK_CALL_PARAMS((char far *text));
int place_cell_payload(int row, int column, void far *payload);
int place_near_actor(qmajik_actor far *actor, void far *payload);
int play_sound_effect();
int prepend_node();
int random_below();
char far *read_text_input QMAJIK_CALL_PARAMS((char far *text));
int replant_party();
int report_cell_group_failure(char far *message);
int resolve_actor_attack();
int roll_dice_total();
int run_to_hit_handlers(void far *record, qmajik_item far *owner, int base_to_hit);
qmajik_item far *select_applicable_object QMAJIK_CALL_PARAMS(( qmajik_actor far *actor, int selection_kind));
int set_record_state();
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
qmajik_holder_record far *take_holder_of_creature( qmajik_holder_record far * far *head, void far *key);
qmajik_holder_record far *take_holder_of_item( qmajik_holder_record far * far *head, void far *key);
int total_actor_effect();
int unlink_actor_node();
int unlink_node_from();
int write_message_line(char far *text);
long atol();
void far *farmalloc(unsigned long bytes);
int read();
int sprintf(char far *destination, const char far *format, ...);

#endif
