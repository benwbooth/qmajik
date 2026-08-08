#ifndef QMAJIK_STARTUP_MESSAGE_DATA_H
#define QMAJIK_STARTUP_MESSAGE_DATA_H

/* These are ordinary file-scope strings in the historical declaration order.
   They deliberately remain separate symbols while their contiguous placement
   is checked by the exact Turbo C/TLINK build. */
extern char startup_out_of_memory_message[];
extern char startup_monclock_not_incremented[];
extern char startup_cannot_hear_feet[];
extern char startup_footsteps_awoke_monster[];
extern char startup_actor_subject_prefix[];
extern char startup_actor_seen_suffix[];
extern char startup_continue_prompt[];
extern char startup_arrow_key_help[];
extern char startup_quit_command[];
extern char startup_pickup_command[];
extern char startup_cast_command[];
extern char startup_inventory_command[];
extern char startup_put_in_pack_command[];
extern char startup_get_from_pack_command[];
extern char startup_wear_command[];
extern char startup_takeoff_command[];
extern char startup_quaff_command[];
extern char startup_zap_command[];
extern char startup_eat_command[];
extern char startup_run_command[];
extern char startup_wait_command[];
extern char startup_help_command[];
extern char startup_operate_command[];
extern char startup_move_map_command[];
extern char startup_center_screen_command[];
extern char startup_yell_command[];
extern char startup_options_command[];
extern char startup_equipment_command[];
extern char startup_drop_command[];
extern char startup_throw_command[];
extern char startup_examine_command[];
extern char startup_search_command[];
extern char startup_bash_command[];
extern char startup_downstairs_command[];
extern char startup_upstairs_command[];
extern char startup_parley_command[];
extern char startup_disarm_command[];
extern char startup_kick_command[];
extern char startup_jump_command[];
extern char startup_name_command[];
extern char startup_commune_command[];
extern char startup_weight_command[];
extern char startup_status_command[];
extern char startup_command_summary_title[];
extern char startup_overspeed_warning[];
extern char startup_die_or_wait_question[];
extern char startup_quit_question[];
extern char startup_run_word[];
extern char startup_broken_stairs_message[];
extern char startup_help_hint[];
/* Recovered short internal panic code used when the event pool is empty. */
extern char event_pool_exhausted_code[];
extern char startup_status_effect_prefix[];

#endif
