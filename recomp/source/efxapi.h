#ifndef QMAJIK_EFXAPI_H
#define QMAJIK_EFXAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for effect actions. */
int activate_special_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int apply_conditional_damage();
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int change_focus_glyph_a();
int change_focus_glyph_b();
int change_focus_glyph_v();
int clear_blindness_status();
int create_actor_touch_effect();
int create_curse_effects();
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int drain_aura_bearer();
int drain_experience_level();
int mix_carried_potions();
int npc_seek_wander_tick();
int release_bound_actor();
int remove_item_curse();
int select_mode_six_and_show_text();
int show_if_selected_record();
int spawn_timed_context_effect(qmajik_actor far *unused_actor, qmajik_item far *unused_item);
int summon_monster_by_name();
int tame_monster();
int tamed_follower_turn();
int teleport_actor();
int teleport_group_action();
int yell_at_tamed_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void redraw_current_game_screen(void);

#endif
