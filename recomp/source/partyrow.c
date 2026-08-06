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

#include "itemeff.c"
#include "stockgen.c"
#define record_count_for_kind count_table_entries
#define create_random_record manufacture_item
#define place_random_record place_on_map
#include "randrec.c"
#undef place_random_record
#undef create_random_record
#undef record_count_for_kind
#define create_generation_record make_record
#include "itemmake.c"
#undef create_generation_record
#include "genlink.c"
#define display_message write_message_line
#include "gemwin.c"
#undef display_message
