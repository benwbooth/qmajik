#include "gstate.h"
/* Original actor-navigation translation unit, recovered from
   MAJIK.EXE: umbrella that #includes the rest/jump/track/retreat
   fragments, then the parley/wound/steal/follow/wear/flight half, in
   the executable's exact emission order.  Fragment include order and
   the data definitions in d2844.c are load-bearing. */

#define QMAJIK_C2844_SHARED_DATA 1
#define QMAJIK_NAV_TRANSLATION_UNIT

extern void far *find_record_by_key_8();
extern void far *create_at_head_8();
extern int choose_random_action();
extern int try_actor_direction_fallbacks();
extern int actor_minimum_value();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern int write_message_line();
extern int remove_actor_effect_chain();
extern int select_record_mode();
extern int play_sound_effect();
extern int object_attempt_step();
extern char far *describe_related_owner();


#define actor_status rest_actor_status
#define effect_record rest_effect_record
#define actor_record rest_actor_record
#define shared_actor_state_record rest_shared_actor_state_record
#include "rest.c"
#undef shared_actor_state_record
#undef actor_record
#undef effect_record
#undef actor_status

#define linked_target confused_linked_target
#define target_links confused_target_links
#define actor_record confused_actor_record
#define shared_actor_state_record confused_shared_actor_state_record
#define behavior_actor confused_behavior_actor
#include "alconf.c"
#undef behavior_actor
#undef shared_actor_state_record
#undef actor_record
#undef target_links
#undef linked_target

#include "jump.c"

#undef QMAJIK_SEGMENT
#define QMAJIK_SEGMENT 0x2844
#include "moreact.c"
#undef QMAJIK_SEGMENT

#define actor_record navigation_actor_record
#define shared_navigation_state_record navigation_shared_state_record
#include "navigate.c"
#undef shared_navigation_state_record
#undef actor_record

#define QMAJIK_SEGMENT 0x2844
#include "puremore.c"
#undef QMAJIK_SEGMENT

#include "track.c"

#define actor_record fallback_actor_record
#define direction_neighbors fallback_direction_neighbors
#define shared_direction_state_record fallback_shared_direction_state_record
#include "dirtry.c"
#undef shared_direction_state_record
#undef direction_neighbors
#undef actor_record

/* The first half's fragment macros must not leak into the parley half. */
#undef current_actor
#undef active_actor_head
#undef selected_record
#undef active_record
#undef selected_actor
#undef shared_actor_state
#undef jump_actor_groups
#undef jump_message_buffer
#undef tracking_message_buffer
#undef shared_direction_state
#undef shared_navigation_state

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
extern unsigned char display_mode;
extern unsigned char type_data_tail;
extern char near shared_message_buffer[];

/* Common declarations whose callers use different recovered structure tags. */
extern void far *find_record_by_key_8();
extern void far *notify_matching_items();
extern int actor_minimum_value();
extern int total_actor_effect();
extern int unlink_actor_node();
extern int insert_inventory_chain();
extern int visit_action_nodes();
extern char far *describe_related_owner();
extern long find_visible_actor();
extern int path_reaches_coordinate();
extern int select_record_mode();
extern int strcpy();
extern int strcat();
extern int sprintf();
extern int write_message_line();
extern int play_sound_effect();

#define QMAJIK_C284_TRANSLATION_UNIT 1
#include "wr2844.c"
#include "actionh.c"
#include "d2844.c"
#include "wound.c"
#include "steal.c"
#include "follow.c"
#include "actslave.c"
#include "targdraw.c"
#include "flight.c"
