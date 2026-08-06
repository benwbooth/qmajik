#ifndef QMAJIK_MAPAPI_H
#define QMAJIK_MAPAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for map generation. */
int blast_around QMAJIK_CALL_PARAMS((int center_row, int center_column));
int blast_circle QMAJIK_CALL_PARAMS((int center_row, int center_column));
int blast_close_circle QMAJIK_CALL_PARAMS((int center_row, int center_column));
int blast_wide_circle QMAJIK_CALL_PARAMS((int center_row, int center_column));
int build_large_map_feature QMAJIK_CALL_PARAMS((int base_row, int base_column));
int build_small_map_feature QMAJIK_CALL_PARAMS((int base_row, int base_column));
int build_square_map_feature QMAJIK_CALL_PARAMS((int base_row, int base_column));
int carve_random_map_rectangle QMAJIK_CALL_PARAMS((int center_row, int center_column));
int carve_room QMAJIK_CALL_PARAMS((int row, int column));
int centred_roll();
int choose_rubble_glyph QMAJIK_CALL_PARAMS((void));
int clear_all_cells QMAJIK_CALL_PARAMS((void));
int clear_message_area();
int create_random_map_paths QMAJIK_CALL_PARAMS((void));
int darken_rooms QMAJIK_CALL_PARAMS((void));
int dig_corridor QMAJIK_CALL_PARAMS((int row, int column, int direction, int size));
int draw_image_run QMAJIK_CALL_PARAMS((int column, int row));
int generate_expanding_map_paths QMAJIK_CALL_PARAMS((void));
int generate_large_map QMAJIK_CALL_PARAMS((void));
int generate_level_map QMAJIK_CALL_PARAMS((void));
int generate_terrain_path QMAJIK_CALL_PARAMS((int start_row, int start_column, int target_row, int target_column, int stop_kind));
int place_surrounding_map_features QMAJIK_CALL_PARAMS((int row, int column));
int place_ten_generated_items QMAJIK_CALL_PARAMS((void));
int populate_random_linked_records();
int position_in_bounds();
int prepare_record QMAJIK_CALL_PARAMS((int far *record, int kind, int strength, int magnitude, int tag, int handler));
int random_below();
int raze_the_map QMAJIK_CALL_PARAMS((void));
int report_cell_group_failure(char far *message);
int scatter_small_map_features QMAJIK_CALL_PARAMS((void));
int scroll_message_area QMAJIK_CALL_PARAMS((void));
int show_closed_door_message();
int show_cursed_item_message(int unused_context, int unused_code);
int show_triggered_trap_message();
int show_wall_collision_message(qmajik_actor far *unused_actor, long unused_movement_mode);
int spawn_level_supplies QMAJIK_CALL_PARAMS((int dungeon_level));
int stock_enclosure_room();
int trace_veins QMAJIK_CALL_PARAMS((qmajik_map_walk_style style, int requested_marks));
int wall_enclosure QMAJIK_CALL_PARAMS((int center_row, int center_column, int entrance_side));
int wall_fixed_map_rectangle QMAJIK_CALL_PARAMS((void));
int wall_the_border QMAJIK_CALL_PARAMS((void));
int write_message_line(char far *text);

#endif
