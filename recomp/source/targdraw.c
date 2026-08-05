#include "qapi.h"
#include "actors.h"
/* Visible-quarry map blink wrapper recovered from MAJIK.EXE. */

typedef qmajik_actor target_blink_context;

#ifndef __clang__
extern int blink_map_position(unsigned char glyph, int row, int column);
#endif

/* Blink the square of the creature's quarry on the map, unless the
   quarry is gone (state 0x80) or nothing has been fixed on. */
int blink_visible_target(target_blink_context far *context)
{
    if (context->quarry != 0 && (context->quarry->state_flags & QMAJIK_CREATURE_GONE) == 0)
        blink_map_position(context->quarry->glyph,
                           context->quarry->row,
                           context->quarry->column);
    return 0;
}
