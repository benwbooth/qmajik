#ifndef QMAJIK_MAPAPI_H
#define QMAJIK_MAPAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for map generation. */
int blast_around(int center_row, int center_column);
int blast_circle(int center_row, int center_column);
int blast_close_circle(int center_row, int center_column);
int blast_wide_circle(int center_row, int center_column);
int build_large_map_feature(int base_row, int base_column);
int build_small_map_feature(int base_row, int base_column);
int build_square_map_feature(int base_row, int base_column);
int carve_random_map_rectangle(int center_row, int center_column);
int carve_room(int row, int column);
int centred_roll();
int choose_rubble_glyph(void);
int clear_all_cells(void);
int clear_message_area();
int create_random_map_paths(void);
int darken_rooms(void);
int dig_corridor(int row, int column, int direction, int size);
int draw_image_run(int column, int row);
int generate_expanding_map_paths(void);
int generate_large_map(void);
int generate_level_map(void);
int generate_terrain_path(int start_row, int start_column, int target_row, int target_column, int stop_kind);
int place_surrounding_map_features(int row, int column);
int place_ten_generated_items(void);
int populate_random_linked_records();
int position_in_bounds();
int prepare_record(int far *record, int kind, int strength, int magnitude, int tag, int handler);
int random_below();
int raze_the_map(void);
int report_cell_group_failure();
int scatter_small_map_features(void);
int scroll_message_area(void);
int show_closed_door_message();
int show_cursed_item_message();
int show_triggered_trap_message();
int show_wall_collision_message();
int spawn_level_supplies(int dungeon_level);
int stock_enclosure_room();
int trace_veins(qmajik_map_walk_style style, int requested_marks);
int wall_enclosure(int center_row, int center_column, int entrance_side);
int wall_fixed_map_rectangle(void);
int wall_the_border(void);
int write_message_line();

#endif
