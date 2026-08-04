#include "gstate.h"
/* Final contiguous default-frame C254C module run. */

extern unsigned char display_mode;
extern unsigned char nd003a;
extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
extern int write_message_line();
extern void destroy_actor();
extern int random_below();
extern int play_sound_effect();
extern void far *remove_actor_record();
extern int place_map_object();
extern void far *find_record_by_key_8();
extern void far *find_record_by_key_14();
extern int actor_minimum_value();
extern int record_is_in_view();
extern int pick_map_target();
extern int cell_accepts_object();
extern void collect_related_nodes();
extern int map_cell_glyph();
extern int position_is_in_view();
extern void moveto();
extern void putimage();
extern int draw_game_text();
extern void merge_source_lists();
extern int adjust_scrolling_view();
extern int refresh_actor_view_edges();
extern int recycle_node_chain();
extern int select_record_mode();
extern int strcpy();
extern int path_reaches_coordinate();

#include "sa254c.c"
#include "burnfx.c"
#define actor_record blind_actor_record
#define shared_actor_state_record blind_shared_actor_state_record
#include "blind.c"
#undef shared_actor_state_record
#undef actor_record
#include "mixpot.c"
#include "specialo.c"
#include "maptrgt.c"
