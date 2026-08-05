#ifndef QMAJIK_ITCAPI_H
#define QMAJIK_ITCAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for item commands and invocation. */
#ifndef __clang__
int strcat();
#endif
#ifndef __clang__
int strcpy();
#endif
#ifndef __clang__
int strlen(char far *text);
#endif
int appraise_actor(qmajik_actor far *actor);
int clear_food_abuse();
int count_record_chain(struct counted_record far *record);
int feed_actor();
int hunger_progression_turn();
int invoke_equipped_abilities(qmajik_actor far *actor);
int invoke_item_or_ability(qmajik_actor far *actor);
int move_toward_linked_actor();
int place_current_linked_target();
int quaff_item(qmajik_actor far *actor);
int text_different(char far *left, char far *right);
int update_actor_wandering();
qmajik_item far *select_applicable_object( qmajik_actor far *actor, int selection_kind);
void far * allocate_from_pool();
void far *pick_menu_object(char far *prompt);

#endif
