#ifndef QMAJIK_WRLDAPI_H
#define QMAJIK_WRLDAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for world data and item definitions. */
char far * format_item_display_name();
int apply_material_reaction QMAJIK_CALL_PARAMS((qmajik_actor far *actor, qmajik_item far *source, int amount));
int clear_bytes();
int inspect_current_cell(qmajik_item far *object, long unused_transition_mode);
int place_door();
int randomize_text QMAJIK_CALL_PARAMS((char far *text));
unsigned int map_cell_glyph();

#endif
