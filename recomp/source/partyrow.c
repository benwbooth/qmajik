/* Randomized map-row text, glyph, and party-head unit (C0D01). */

#include "worlddef.h"

#define value_record row_value_record
#define map_cell row_map_cell
#define map_row row_map_row
#define flag_record row_flag_record
#define pointer_flags row_pointer_flags
#define map_grid row_map_grid
#include "txtrand.c"
#undef map_grid
#undef pointer_flags
#undef flag_record
#undef map_row
#undef map_cell
#undef value_record

#include "mapglyph.c"

#define QMAJIK_PARTYALL_HEAD_ONLY
#include "partyall.c"
#undef QMAJIK_PARTYALL_HEAD_ONLY
