/* Original positioned and area-effect translation unit. */

#define QMAJIK_EFFECT_TRANSLATION_UNIT
#define QMAJIK_TYPEDATA_EXTERNAL

#include "pathmark.c"
#undef grid_cells
#undef map_marks

#define compact_position chain_compact_position
#define effect_record chain_effect_record
#define type_definition chain_type_definition
#include "poschain.c"
#undef type_definition
#undef effect_record
#undef compact_position

#define QMAJIK_PART 1
#include "posexec.c"
#undef QMAJIK_PART

#include "itemexec.c"
#undef item_cell_groups
#undef item_screen
#undef item_shared

#define QMAJIK_PART 2
#include "posexec.c"
#undef QMAJIK_PART
#undef position_actor_groups
#undef position_object_groups
#undef position_screen
#undef position_shared

#define effect_record dispatch_effect_record
#define effect_owner dispatch_effect_owner
#define kind_node dispatch_kind_node
#define kind_descriptor dispatch_kind_descriptor_record
#define dispatch_shared_state dispatch_kind_shared_state
#include "dispkind.c"
#undef dispatch_shared
#undef dispatch_shared_state
#undef kind_descriptor
#undef kind_node
#undef effect_owner
#undef effect_record

#include "sight.c"
#undef parked_glyph
#undef wipe_image
#undef step_down
#undef step_across
#undef view_left
#undef view_top
#undef terrain_table
#undef hero

#define value_record effect_leaf_value_record
#define map_cell effect_leaf_map_cell
#define map_row effect_leaf_map_row
#define flag_record effect_leaf_flag_record
#define QMAJIK_SEGMENT 0x1de8
#include "leaves.c"
#undef QMAJIK_SEGMENT
#undef flag_record
#undef map_row
#undef map_cell
#undef value_record

#define actor_record view_edge_actor_record
#include "viewedge.c"
#undef actor_record

#include "areafx.c"
#undef area_shared
#include "efsprd.c"
#undef spread_map

#define map_cell amount_map_cell
#define map_row amount_map_row
#define display_cell amount_display_cell
#define display_row amount_display_row
#define shared_map_state_record amount_shared_map_state_record
#include "cellupd.c"
#undef object_table
#undef shared_map_state
#undef shared_map_state_record
#undef display_row
#undef display_cell
#undef map_row
#undef map_cell

#define compact_position wrapper_compact_position
#define actor_position wrapper_actor_position
#define effect_record wrapper_effect_record
#define type_definition wrapper_type_definition
#include "poswrap.c"
#undef type_definition
#undef effect_record
#undef actor_position
#undef compact_position

#include "actexec.c"
#undef action_focus_actor
#include "linewalk.c"
#undef line_screen
#undef line_shared

#define actor_record chain_actor_record
#define effect_record actor_chain_effect_record
#define type_definition actor_chain_type_definition
#define actor_state_record actor_chain_state_record
#include "acteff.c"
#undef actor_state
#undef apply_positioned_amount
#undef actor_state_record
#undef type_definition
#undef effect_record
#undef actor_record

