/* Contiguous C254C run spanning teleport and focus-glyph code. */

#include "teleport.c"
#define actor_record focus_actor_record
#define display_cell focus_display_cell
#include "focusg.c"
#undef display_cell
#undef actor_record
