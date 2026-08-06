#ifndef QMAJIK_POLCALL_H
#define QMAJIK_POLCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the pool allocation and intrusive lists Turbo C translation unit. */
qmajik_actor far *allocate_creature_record QMAJIK_CALL_PARAMS((void));
void far * far * allocate_equipment_slots();
void far * allocate_from_pool();
qmajik_item far *allocate_item_record QMAJIK_CALL_PARAMS((void));
qmajik_effect_record far * allocate_pool_record();
int any_effect_handles();
int apply_material_reaction QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *source, int amount));
int create_actor_position_record();
char far * describe_related_owner();
void far * destroy_actor();
int detach_and_free_effect();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
int find_visible_actor();
int free_record_chain();
int gather_square_records(qmajik_holder_record far * far *holder_head, qmajik_holder_record far * far *output, qmajik_actor far *owner);
int intercept_damage_with_shield();
int melee_apply_hit_damage();
int play_sound_effect();
int random_below();
int rebuild_related_references QMAJIK_CALL_PARAMS((void));
int reclaim_freed_records();
int reclaim_released_creatures();
int reclaim_released_items();
int recycle_event();
int release_creature_record QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int release_item_chain();
int release_pointer_bundle();
void far * remove_actor_record();
int remove_stale_holders QMAJIK_CALL_PARAMS((qmajik_holder_record far * far *head));
int report_cell_group_failure(char far *message);
int resolve_actor_attack();
int roll_dice_total();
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
qmajik_holder_record far * take_holder_of_record();
int total_actor_effect();
int unlink_node_from_tail_order();
int visible_actor_reaction();
int write_message_line(char far *text);
int read();
int sprintf(char far *destination, const char far *format, ...);

#endif
