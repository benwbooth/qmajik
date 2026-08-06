#ifndef QMAJIK_MAPCALL_H
#define QMAJIK_MAPCALL_H

#include "apitypes.h"

/* Canonical C89 declarations for the map generation Turbo C translation unit. */
int add_node_chain_to_cell();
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
int clamp_map_column QMAJIK_CALL_PARAMS((int map_column));
int clamp_map_row QMAJIK_CALL_PARAMS((int map_row));
int clamp_panel_column QMAJIK_CALL_PARAMS((int panel_column));
int clamp_panel_row QMAJIK_CALL_PARAMS((int panel_row));
int clear_all_cells QMAJIK_CALL_PARAMS((void));
int clear_bytes();
int clear_message_area();
int clear_other_flags(qmajik_actor far *record, unsigned char mask);
int clear_terrain_grid();
int create_chained_cell_entity QMAJIK_CALL_PARAMS((int row, int column));
int create_level_cell_entity QMAJIK_CALL_PARAMS((int row, int column));
int create_random_map_paths QMAJIK_CALL_PARAMS((void));
int darken_rooms QMAJIK_CALL_PARAMS((void));
int decay_record(qmajik_pool_record far *owner, qmajik_pool_record far *record);
int dig_corridor QMAJIK_CALL_PARAMS((int row, int column, int direction, int size));
int draw_game_text(int color, char far *text);
int draw_image_run QMAJIK_CALL_PARAMS((int column, int row));
int drop_hoard();
void far *find_record_by_kind(qmajik_effect_record far *record, int kind);
int generate_expanding_map_paths QMAJIK_CALL_PARAMS((void));
int generate_large_map QMAJIK_CALL_PARAMS((void));
int generate_level_map QMAJIK_CALL_PARAMS((void));
int generate_terrain_path QMAJIK_CALL_PARAMS((int start_row, int start_column, int target_row, int target_column, int stop_kind));
int insert_node_after();
void far * make_record();
qmajik_item far * manufacture_item();
int map_has_opposite_open_neighbors QMAJIK_CALL_PARAMS((int row, int column));
int map_neighborhood_is_walled QMAJIK_CALL_PARAMS((int row, int column));
int mark_square(int row, int column, int ignored_level);
int mark_terrain_grid();
int matching_cell_near_step QMAJIK_CALL_PARAMS((register int row, register int column, qmajik_direction direction, int kind));
int normalize_inner_map_state_eight QMAJIK_CALL_PARAMS((void));
int normalize_map_state_six QMAJIK_CALL_PARAMS((void));
int place_door();
int place_on_map();
int place_surrounding_map_features QMAJIK_CALL_PARAMS((int row, int column));
int place_ten_generated_items QMAJIK_CALL_PARAMS((void));
int play_alternating_tones();
int play_sound_effect();
int play_tone_sweep();
unsigned pointer_flag_mask QMAJIK_CALL_PARAMS((struct pointer_flags far *record));
int populate_generated_items();
int populate_level_actors QMAJIK_CALL_PARAMS((int depth, int reuse_one_random_kind));
int populate_random_linked_records();
int position_in_bounds();
int prepare_record QMAJIK_CALL_PARAMS((int far *record, int kind, int strength, int magnitude, int tag, int handler));
int random_below();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
int raze_the_map QMAJIK_CALL_PARAMS((void));
unsigned read_key_code();
int rebuild_related_references QMAJIK_CALL_PARAMS((void));
int record_value_plus();
int remove_cell_object();
int remove_creature_at();
int remove_map_cell_link();
int report_cell_group_failure(char far *message);
int reset_square(int row, int column, int unused_level);
int roll_dice_total();
int scatter_small_map_features QMAJIK_CALL_PARAMS((void));
int scroll_message_area QMAJIK_CALL_PARAMS((void));
int set_square_kind(int row, int column, int state, int unused_level);
int show_closed_door_message();
int show_cursed_item_message(int unused_context, int unused_code);
int show_triggered_trap_message();
int show_wall_collision_message(qmajik_actor far *unused_actor, long unused_movement_mode);
int spawn_level_supplies QMAJIK_CALL_PARAMS((int dungeon_level));
int stock_enclosure_room();
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcat(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcat(char far *destination, const char far *source);
#endif
#endif
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcpy(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcpy(char far *destination, const char far *source);
#endif
#endif
int strlen(char far *text);
int text_different QMAJIK_CALL_PARAMS((char far *left, char far *right));
int trace_veins QMAJIK_CALL_PARAMS((qmajik_map_walk_style style, int requested_marks));
int unlink_and_recycle_record(qmajik_pool_record far *record);
int wall_enclosure QMAJIK_CALL_PARAMS((int center_row, int center_column, int entrance_side));
int wall_fixed_map_rectangle QMAJIK_CALL_PARAMS((void));
int wall_the_border QMAJIK_CALL_PARAMS((void));
int write_message_line(char far *text);
int __abs__(int operand);
int abs();
int build_structured_map();
int build_varied_map();
void carve_bresenham_corridor();
int carve_circular_room();
int carve_directional_wedge();
int carve_disk_with_pillars();
int carve_map_line();
int carve_radial_wedges_and_scatter();
int carve_random_room();
void carve_random_walk_corridors();
int carve_rect_room_with_block();
int carve_room_and_populate();
int carve_small_circular_room();
int carve_spoke_room();
int close();
void delay();
int ellipse_random_below();
void exit();
int fatal_error();
int getch();
void getimage();
int initialize_map_grid();
int mapwalk_random_below();
int moveto();
void nosound();
int open();
int pathgen_random();
int position_is_open();
int putimage();
int rand();
int random_one_to();
int random_scatter_below();
int read();
void rectangle();
void replace_cell_state_6_with_2();
void scatter_random_kind25_deductions();
void scatter_random_object_groups();
void set_inner_cells_state_8_to_3();
void set_map_border_walls();
void sound();
int sprintf(char far *destination, const char far *format, ...);
int trap_position_is_valid();
void walk_scatter_features();

#endif
