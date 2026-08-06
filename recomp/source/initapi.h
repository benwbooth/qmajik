#ifndef QMAJIK_INITAPI_H
#define QMAJIK_INITAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for game initialization. */
int adjust_scrolling_view(int row, int column, register int direction, register int margin, unsigned char display_style);
int any_effect_handles();
int apply_effect_if_type_matches();
int can_see_coordinate();
int choose_direction_away QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_actor far *target));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_terrain_grid();
int count_rank_entries_within QMAJIK_CALL_PARAMS((qmajik_item_variant far *record, int threshold, int maximum));
int create_event_record(int repeat_period, void far *first_argument, void far *second_argument, void far *third_argument, int delay, int callback, int integer_argument);
int creature_turn();
int deity_favor_tick();
int detach_and_free_effect();
int detach_and_free_object_run();
int direction_from_delta();
int dispatch_deferred_events QMAJIK_CALL_PARAMS((int clock));
int enqueue_event();
int free_event QMAJIK_CALL_PARAMS((qmajik_event_record far *record));
int help_screen(void);
int initialize_level(int unused_level, int unused_entrance);
int map_has_opposite_open_neighbors QMAJIK_CALL_PARAMS((int row, int column));
int map_neighborhood_is_walled QMAJIK_CALL_PARAMS((int row, int column));
int mark_line_path QMAJIK_CALL_PARAMS((int start_row, int start_column, int target_row, int target_column, int pass_kind_three));
int mark_terrain_grid();
int normalize_inner_map_state_eight QMAJIK_CALL_PARAMS((void));
int normalize_map_state_six QMAJIK_CALL_PARAMS((void));
int pick_map_target();
int player_input_loop();
int position_is_in_view();
int prepare_direction QMAJIK_CALL_PARAMS((char far *actor, int scrambled));
int read_and_route_key QMAJIK_CALL_PARAMS((void));
int record_is_in_view();
int recycle_event();
int redraw_map_viewport();
int roll_dice_total();
int run_leaving_handlers QMAJIK_CALL_PARAMS((qmajik_effect_record far *owner, qmajik_effect_record far *record));
int run_phase_turns QMAJIK_CALL_PARAMS((int clock));
int run_tag_holder();
int run_tag_items();
int update_actor_awareness QMAJIK_CALL_PARAMS((qmajik_actor far *actor));
int wait_for_continue_key QMAJIK_CALL_PARAMS((void));
qmajik_actor far * find_visible_actor();
qmajik_effect_record far * prepend_effect_record();
qmajik_effect_record far *prepend_contents_record QMAJIK_CALL_PARAMS((qmajik_effect_container far *owner, int kind, int strength, int magnitude, int tag, int handler));
qmajik_event_record far * allocate_event_record();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
unsigned read_key_code();
void far *find_item_by_variant QMAJIK_CALL_PARAMS((qmajik_item far *item, int variant));
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
void far *find_record_by_tag(qmajik_effect_record far *record, int tag);
void out_of_memory_exit QMAJIK_CALL_PARAMS((void));
void prepend_owner_record QMAJIK_CALL_PARAMS((qmajik_pool_record far *owner, int kind, int strength, int magnitude, int tag, int handler));

#endif
