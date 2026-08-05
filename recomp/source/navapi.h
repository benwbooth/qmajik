#ifndef QMAJIK_NAVAPI_H
#define QMAJIK_NAVAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for navigation and interaction. */
int action_t_for_actor(qmajik_actor far *actor);
int action_w_for_actor(qmajik_actor far *actor);
int apply_pool_immersion();
int apply_record_delta(qmajik_actor far *from, qmajik_actor far *to);
int blink_visible_target(qmajik_actor far *context);
int choose_random_action();
int clear_node_marks(qmajik_actor far *record);
int confused_wander_or_pursue_tick();
int detach_selected_item(qmajik_actor far *actor, qmajik_item far *selected);
int parley_spell_endowment(qmajik_actor far *teacher, qmajik_actor far *student, int level_difference);
int parley_with_monster(qmajik_actor far *actor);
int possibly_land();
int resolve_actor_theft();
int shopkeeper_track_customer();
int start_flying();
int takeoff_selected_item(qmajik_actor far *actor, qmajik_item far *selected);
int try_actor_direction_fallbacks();
int update_actor_jump();
int update_actor_rest();
int wake_on_noise();
int wear_selected_item(qmajik_actor far *actor, qmajik_item far *selected);
void choose_retreat_direction();

#endif
