#ifndef QMAJIK_TYPEAPI_H
#define QMAJIK_TYPEAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for master type dispatch. */
int apply_actor_action();
int apply_actor_effect_chain();
int apply_bounded_area();
int apply_effect_at_actor_position();
int apply_effect_at_compact_position();
int apply_pair_at_actor_position(qmajik_actor far *actor, qmajik_effect_record far *source);
int apply_pair_at_compact_position(qmajik_item far *position, qmajik_effect_record far *source);
int apply_positioned_chain();
int begin_actor_touch();
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int count_adjacent_kind_two QMAJIK_CALL_PARAMS((int row, int column));
int count_link_groups QMAJIK_CALL_PARAMS((qmajik_item far *record));
int create_actor_position_record();
int dispatch_item_action(char far *actor, char far *item);
int dispatch_kind_descriptor();
int execute_cell_position_callbacks();
int execute_item_callbacks();
int execute_position_callbacks();
int execute_selected_action();
int has_four_kind_transitions QMAJIK_CALL_PARAMS((int row, int column));
int has_two_open_directions();
int keep_sight_line_current QMAJIK_CALL_PARAMS((int row, int column, int ring_row, int ring_column));
int refresh_actor_view_edges();
int select_terrain_direction();
int spread_map_effect(qmajik_effect_record far *source, int row, int column);
int trace_grid_effect();
int update_actor_directed_walk(qmajik_actor far *actor, qmajik_effect_record far *action);
int update_cell_record_amount();
int visible_actor_reaction();
int walk_visible_coordinate_line();

#endif
