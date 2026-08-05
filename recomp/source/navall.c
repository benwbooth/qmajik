#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
#include "legacyio.h"
/* Original actor-navigation translation unit, recovered from
   MAJIK.EXE: umbrella that #includes the rest/jump/track/retreat
   fragments, then the parley/wound/steal/follow/wear/flight half, in
   the executable's exact emission order.  Fragment include order and
   the data definitions in navdata.c are load-bearing. */

#define QMAJIK_NAVIGATION_SHARED_DATA 1
#define QMAJIK_NAV_TRANSLATION_UNIT

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int choose_random_action();
#endif
#ifndef __clang__
extern int try_actor_direction_fallbacks();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif


#define actor_status rest_actor_status
#define effect_record rest_effect_record
#define actor_record rest_actor_record
#define shared_actor_state_record rest_shared_actor_state_record
#include "rest.c"
#undef shared_actor_state_record
#undef actor_record
#undef effect_record
#undef actor_status

#include "alconf.c"

#include "jump.c"

#undef QMAJIK_SEGMENT
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_NAVIGATION
#include "actutil.c"
#undef QMAJIK_SEGMENT

#include "navigate.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_NAVIGATION
#include "recutil.c"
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

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern unsigned char master_variant_table_end;
extern char near shared_message_buffer[];

/* Common declarations whose callers use different recovered structure tags. */
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *notify_matching_items();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int unlink_actor_node();
#endif
#ifndef __clang__
extern int insert_inventory_chain();
#endif
#ifndef __clang__
extern int any_effect_handles();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif

#define QMAJIK_NAVIGATION_TRANSLATION_UNIT 1
#include "recdelta.c"
#include "talkcmd.c"
#include "navdata.c"
#include "wound.c"
#include "steal.c"
#include "follow.c"
#include "actslave.c"
#include "targdraw.c"
#include "flight.c"
