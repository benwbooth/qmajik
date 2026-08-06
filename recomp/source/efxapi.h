#ifndef QMAJIK_EFXAPI_H
#define QMAJIK_EFXAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for effect actions. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta QMAJIK_CALL_PARAMS((qmajik_actor far *from, qmajik_actor far *to));
int accumulate_record_value(qmajik_actor far *record, void far *unused_context);
int activate_special_object QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int apply_conditional_damage();
int apply_current_action_pair(void far *unused_target, qmajik_item far *item);
int apply_effect_if_type_matches();
int apply_guarded_effect();
int apply_two_operations();
int change_focus_glyph_a();
int change_focus_glyph_b();
int change_focus_glyph_v();
int clear_blindness_status();
int create_actor_touch_effect();
int create_curse_effects();
int create_record_effect();
int dispatch_acting_item_failure(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success(void far *unused_target, qmajik_item far *item);
int dispatch_acting_item_success_alt(void far *unused_target, qmajik_item far *item);
int drain_aura_bearer();
int drain_experience_level();
int effective_seeing();
int mix_carried_potions();
int move_actor_direction();
int npc_seek_wander_tick();
int release_bound_actor();
int remove_item_curse();
int select_mode_six_and_show_text();
int summon_monster_by_name();
int tame_monster();
int tamed_follower_turn();
int teleport_actor();
int teleport_group_action();
int yell_at_tamed_monster QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
void far * make_record();
void out_of_memory_exit QMAJIK_CALL_PARAMS((void));
void redraw_current_game_screen(void);

#endif
