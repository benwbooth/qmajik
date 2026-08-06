#ifndef QMAJIK_NAVAPI_H
#define QMAJIK_NAVAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for navigation and interaction. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta QMAJIK_CALL_PARAMS((qmajik_actor far *from, qmajik_actor far *to));
int action_t_for_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int action_w_for_actor QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int apply_pool_immersion();
int blink_visible_target QMAJIK_CALL_PARAMS((qmajik_actor far *context));
int choose_random_action(qmajik_actor far *actor, qmajik_pool_record far *unused_effect);
int clear_node_marks QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int confused_wander_or_pursue_tick();
int detach_selected_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *selected));
int parley_spell_endowment QMAJIK_CALL_PARAMS((qmajik_actor far *teacher, qmajik_actor far *student, int level_difference));
int parley_with_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int possibly_land();
int resolve_actor_theft();
int shopkeeper_track_customer();
int start_flying();
int takeoff_selected_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *selected));
int try_actor_direction_fallbacks(qmajik_actor far *actor, int volatile direction);
int update_actor_jump();
int update_actor_rest();
int wake_on_noise();
int wear_selected_item QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *selected));
void choose_retreat_direction();

#endif
