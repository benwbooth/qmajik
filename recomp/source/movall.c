/* Original targeting, movement, food, and quaff translation unit. */

#define QMAJIK_MOVE_TRANSLATION_UNIT

#include "targpick.c"

/* actlink.c's shared tags, renamed for this unit. */
#define linked_target placed_linked_target
#define target_links placed_target_links
#define actor_record placed_actor_record
#define shared_actor_state_record placed_shared_actor_state_record
#define behavior_actor placed_behavior_actor
#include "alplace.c"
#undef behavior_actor
#undef shared_actor_state_record
#undef actor_record
#undef target_links
#undef linked_target

#include "feed.c"
#include "foodfx.c"
#include "fungus.c"
#include "pool.c"

/* leaves.c's shared tags, renamed for this unit. */
#define value_record movement_leaf_value_record
#define map_cell wandering_map_cell
#define map_row wandering_map_row
#define flag_record movement_leaf_flag_record
#define QMAJIK_SEGMENT 0x1bbc
#include "leaves.c"
#undef QMAJIK_SEGMENT
#undef flag_record
#undef map_row
#undef map_cell
#undef value_record

#include "actionwu.c"

/* wander.c's shared tags, renamed for this unit; its cell kind reads
   go through leaves.c's `state` field. */
#define actor_record wandering_actor_record
#define action_record wandering_action_record
#define map_cell wandering_map_cell
#define map_row wandering_map_row
#define confusion_shared_state wandering_confusion_shared_state
#define kind state
#include "wandmove.c"
#undef kind
#undef confusion_shared_state
#undef map_row
#undef map_cell
#undef action_record
#undef actor_record

#include "linkmove.c"
#include "gapcount.c"

/* actionq.c's text helpers are the unit's own strcpy/strcat. */
#define copy_text strcpy
#define append_text strcat
#include "actionq.c"
#undef append_text
#undef copy_text

