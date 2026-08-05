#include "gstate.h"
/* Actor population, status effects, potion mixing, and map targeting. */

extern unsigned char video_class;
extern unsigned char item_definition_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
extern int write_message_line();
extern void destroy_actor();
extern int random_below();
extern int play_sound_effect();
extern void far *remove_actor_record();
extern int place_on_map();
extern void far *find_record_by_kind();
extern void far *find_record_by_tag();
extern int pace_after_effects();
extern int record_is_in_view();
extern int pick_map_target();
extern int cell_accepts_object();
extern void collect_party();
extern int map_cell_glyph();
extern int position_is_in_view();
extern void moveto();
extern void putimage();
extern int draw_game_text();
extern void replant_party();
extern int adjust_scrolling_view();
extern int refresh_actor_view_edges();
extern int free_record_chain();
extern int set_record_state();
extern int strcpy();
extern int can_see_coordinate();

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
