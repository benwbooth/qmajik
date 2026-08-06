#ifndef QMAJIK_ITCAPI_H
#define QMAJIK_ITCAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for item commands and invocation. */
int appraise_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int clear_food_abuse();
int count_record_chain QMAJIK_CALL_PARAMS((struct counted_record far *record));
int feed_actor();
int hunger_progression_turn();
int invoke_equipped_abilities QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int invoke_item_or_ability QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int move_toward_linked_actor();
int pick_map_target();
int place_current_linked_target();
int quaff_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int update_actor_wandering();
qmajik_item far *select_applicable_object QMAJIK_CALL_PARAMS(( qmajik_actor far *actor, int selection_kind));
void far * allocate_from_pool();
void far *pick_menu_object(char far *prompt);

#endif
