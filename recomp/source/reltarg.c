#include "gstate.h"
/* Record release, taming, target selection, and cursor redraw group. */

extern void far *find_record_by_kind();
extern int set_record_state();
extern int write_message_line();
extern int choose_random_action();
extern void try_actor_direction_fallbacks();
extern void update_actor_rest();
extern int strcpy();
extern int strcat();
extern int pick_map_target();
extern void redraw_current_game_screen();

#include "recwrap.c"
#include "tametype.c"
#define effect_record released_effect_record
#define actor_record released_actor_record
#include "freemove.c"
#undef actor_record
#undef effect_record
#undef chase_message
#undef chase_actor_groups
#undef chase_grid
#undef current_actor
#include "yellcmd.c"
#include "curdraw.c"
#undef view_row
#undef view_column
#undef current_actor
