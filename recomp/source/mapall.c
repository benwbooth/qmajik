#define QMAJIK_TURBO_CALL_HEADER "mapcall.h"
#include "qconst.h"
#include "gstate.h"
/*
 * Original map-generation translation unit, recovered from MAJIK.EXE.
 *
 * The fragments below share struct tags (map_cell, map_row,
 * shared_map_state_record), so each include renames them with a
 * fragment prefix first; the function-name defines bind each fragment's
 * link-time helper names to the publics this TU provides. Alias names
 * on the left of the defines are fixed by the fragments' manifests.
 */

#define QMAJIK_NATIVE_DATA_MAP 1
#include "MAPRDATA.C"
#define map_data_base map_runtime_data

#define QMAJIK_MAP_TRANSLATION_UNIT

#include "msgutil.c"

#define pathgen_random random_below
#include "pathgen.c"
#undef pathgen_random

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MAP_GENERATION
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#define map_cell leaf_map_cell
#define map_row leaf_map_row
#include "mapleaf.c"
#undef map_grid
#undef map_row
#undef map_cell
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#define map_cell carve_map_cell
#define map_row carve_map_row
#define shared_map_state_record carve_shared_map_state_record
#include "mapcarve.c"
#undef shared_map_state
#undef shared_map_state_record
#undef map_row
#undef map_cell

#include "circle.c"
#include "radial.c"
#define map_cell clear_area_map_cell
#define map_row clear_area_map_row
#include "clearea.c"
#undef map_grid
#undef map_row
#undef map_cell
#define ellipse_random_below random_below
#include "ellipse.c"
#undef ellipse_random_below
#include "mapfeat.c"
#include "wedge.c"
#define random_scatter_below random_below
#include "cellscat.c"
#undef random_scatter_below

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#define mapwalk_random_below random_below
#include "mapwalk.c"
#undef mapwalk_random_below
#undef QMAJIK_PART

#define QMAJIK_PART QMAJIK_PART_PRIMARY
#define mapwalk_random_below random_below
#include "mapwalk.c"
#undef mapwalk_random_below
#undef QMAJIK_PART

#include "MAPTEXT.C"

#define shared_map_state_record free_shared_map_state_record
#define map_cell free_map_cell
#define map_row free_map_row
#include "gridfree.c"
#undef shared_map_state
#undef map_row
#undef map_cell
#undef shared_map_state_record

#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "gridinit.c"
#undef QMAJIK_PART

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MAP_GENERATION
#define QMAJIK_PART QMAJIK_PART_SECONDARY
#define map_cell leaf_map_cell
#define map_row leaf_map_row
#define map_grid \
    (*(qmajik_map_grid_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#include "mapleaf.c"
#undef map_grid
#undef map_row
#undef map_cell
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#define QMAJIK_PART QMAJIK_PART_SECONDARY
#include "gridinit.c"
#undef QMAJIK_PART

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_MAP_GENERATION
#include "coreutil.c"
#undef QMAJIK_SEGMENT

#define position_is_open position_in_bounds
#define fatal_error report_cell_group_failure
#include "roomloot.c"
#undef fatal_error
#undef position_is_open

#define shared_map_state_record area_shared_map_state_record
#define map_cell area_map_cell
#define map_row area_map_row
#include "maparea.c"
#undef shared_map_state
#undef map_row
#undef map_cell
#undef shared_map_state_record

#define shared_map_state_record population_shared_map_state_record
#define map_cell population_map_cell
#define map_row population_map_row
#include "poprec.c"
#undef shared_map_state
#undef map_row
#undef map_cell
#undef shared_map_state_record

#include "tenitems.c"
#define trap_position_is_valid position_in_bounds
#include "trapgen.c"
#undef trap_position_is_valid

/*
 * mapgen.c's room-shape and pass names, bound to the fragments above.
 * The lockstep shims verified several under their own names: the
 * "circular room" shapes are the blast family (blast_wide_circle,
 * blast_circle, blast_close_circle, blast_around at 0x8063/0x83A2/
 * 0x87E9/0x8DE5), carve_rect_room_with_block is carve_room (0x869B),
 * carve_directional_wedge is dig_corridor (0x8BCA), and
 * scatter_random_kind25_deductions is the room darkener (0x9C9F).
 */
#define random_one_to random_below
#define set_map_border_walls wall_the_border
#define carve_random_walk_corridors generate_expanding_map_paths
#define walk_scatter_features trace_veins
#define carve_random_room carve_random_map_rectangle
#define carve_circular_room blast_wide_circle
#define carve_disk_with_pillars blast_circle
#define carve_directional_wedge dig_corridor
#define carve_rect_room_with_block carve_room
#define carve_spoke_room blast_around
#define carve_radial_wedges_and_scatter place_surrounding_map_features
#define carve_small_circular_room blast_close_circle
#define carve_room_and_populate stock_enclosure_room
#define carve_bresenham_corridor generate_terrain_path
#define scatter_random_kind25_deductions darken_rooms
#define replace_cell_state_6_with_2 normalize_map_state_six
#define set_inner_cells_state_8_to_3 normalize_inner_map_state_eight
#define scatter_random_object_groups populate_random_linked_records
#include "mapgen.c"
#undef scatter_random_object_groups
#undef set_inner_cells_state_8_to_3
#undef replace_cell_state_6_with_2
#undef scatter_random_kind25_deductions
#undef carve_bresenham_corridor
#undef carve_room_and_populate
#undef carve_small_circular_room
#undef carve_radial_wedges_and_scatter
#undef carve_spoke_room
#undef carve_rect_room_with_block
#undef carve_directional_wedge
#undef carve_disk_with_pillars
#undef carve_circular_room
#undef carve_random_room
#undef walk_scatter_features
#undef carve_random_walk_corridors
#undef set_map_border_walls
#undef random_one_to

#include "wallrect.c"
#include "levelsup.c"

#define shared_map_state_record shape_shared_map_state_record
#include "mapshape.c"
#undef shared_map_state
#undef shared_map_state_record

#include "mapscat.c"
#define carve_map_line generate_terrain_path
#include "maprect.c"
#undef carve_map_line
#define initialize_map_grid raze_the_map
#define build_structured_map scatter_small_map_features
#define build_varied_map generate_large_map
#include "mapsetup.c"
#undef build_varied_map
#undef build_structured_map
#undef initialize_map_grid
#include "mapcode.c"
