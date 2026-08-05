#include "qapi.h"
#include "gstate.h"
/* Record release, taming, target selection, and cursor redraw group. */

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int choose_random_action();
#endif
#ifndef __clang__
extern void try_actor_direction_fallbacks();
#endif
#ifndef __clang__
extern void update_actor_rest();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int pick_map_target();
#endif
#ifndef __clang__
extern void redraw_current_game_screen();
#endif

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
