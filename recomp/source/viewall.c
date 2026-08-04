/* Original viewport, help, and player-input translation unit. */

#define QMAJIK_VIEW_TRANSLATION_UNIT
#define map_cell view_leaf_map_cell
#define map_row view_leaf_map_row
#define value_record view_leaf_value_record
#define flag_record view_leaf_flag_record
#define pointer_flags view_leaf_pointer_flags
#include "lc041d.c"
#undef pointer_flags
#undef flag_record
#undef value_record
#undef map_row
#undef map_cell
#undef QMAJIK_PART
#include "viewpan.c"
#define value_record roll_value_record
#define map_cell roll_map_cell
#define map_row roll_map_row
#define map_grid roll_map_grid
#define flag_record roll_flag_record
#define pointer_flags roll_pointer_flags
#include "la041d.c"
#undef QMAJIK_PART
#undef pointer_flags
#undef flag_record
#undef map_grid
#undef map_row
#undef map_cell
#undef value_record
#include "gapkey.c"
#include "viewdraw.c"
#include "misview.c"
#include "help.c"
#include "dirhelp.c"
#include "inploop.c"
