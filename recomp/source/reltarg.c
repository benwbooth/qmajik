#include "qapi.h"
#include "gstate.h"
/* Record release, taming, target selection, and cursor redraw group. */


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
