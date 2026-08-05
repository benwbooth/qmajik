/* Original actor path-selection and item-dispatch translation unit. */

#define QMAJIK_PATH_TRANSLATION_UNIT
#define QMAJIK_TYPEDATA_EXTERNAL

#include "tablink.c"
#include "reactrnd.c"
#undef reaction_actor_definitions
#undef shared_reaction_state

#define actor_record positioned_actor_record
#include "spawnpos.c"
#undef actor_record

#define actor_record walking_actor_record
#define action_record walking_action_record
#define shared_actor_state_record walking_shared_actor_state_record
#include "dirwalk.c"
#undef shared_actor_state
#undef shared_actor_state_record
#undef action_record
#undef actor_record

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
#include "gridcalc.c"
#undef current_level
#undef item_groups
#undef direction_links
#undef direction_rows
#undef direction_columns
#undef grid_cells
#undef QMAJIK_SEGMENT

#include "openadj.c"
#undef direction_rows
#undef direction_columns
#include "dirpath.c"
#undef dirpath_actor_groups
#undef dirpath_object_groups
#undef dirpath_shared

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_TYPE_SYSTEM
#include "useitem.c"
#undef object_selection_state
#undef map_actor_heads
#undef map_object_heads
#undef world_grid
#undef current_actor
#undef QMAJIK_SEGMENT

