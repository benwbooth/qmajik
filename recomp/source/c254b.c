#include "gstate.h"
/* Second contiguous default-frame C254C module run. */

extern void far *find_record_by_key_8();
extern int select_record_mode();
extern int write_message_line();
extern int choose_random_action();
extern void try_actor_direction_fallbacks();
extern void update_actor_rest();
extern int strcpy();
extern int strcat();
extern int pick_map_target();
extern void redraw_current_game_screen();

#include "wr254c.c"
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
#include "actionyu.c"
#include "curdraw.c"
#undef view_row
#undef view_column
#undef current_actor
