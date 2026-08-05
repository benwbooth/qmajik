#include "qapi.h"
#include "gstate.h"
/* Actor population, status effects, potion mixing, and map targeting. */

extern unsigned char video_class;
extern unsigned char item_definition_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern void destroy_actor();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern void far *remove_actor_record();
#endif
#ifndef __clang__
extern int place_on_map();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void far *find_record_by_tag();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int record_is_in_view();
#endif
#ifndef __clang__
extern int pick_map_target();
#endif
#ifndef __clang__
extern int cell_accepts_object();
#endif
#ifndef __clang__
extern void collect_party();
#endif
#ifndef __clang__
extern int map_cell_glyph();
#endif
#ifndef __clang__
extern int position_is_in_view();
#endif
#ifndef __clang__
extern void moveto();
#endif
#ifndef __clang__
extern void putimage();
#endif
#ifndef __clang__
extern int draw_game_text();
#endif
#ifndef __clang__
extern void replant_party();
#endif
#ifndef __clang__
extern int adjust_scrolling_view();
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif
#ifndef __clang__
extern int free_record_chain();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int can_see_coordinate();
#endif

#include "popactor.c"
#include "burnfx.c"
#define actor_record blind_actor_record
#define shared_actor_state_record blind_shared_actor_state_record
#include "blind.c"
#undef shared_actor_state_record
#undef actor_record
#include "mixpot.c"
#include "specialo.c"
#include "maptrgt.c"
