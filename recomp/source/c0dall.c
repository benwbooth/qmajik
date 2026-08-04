/* Recovered C0D code unit and its owning initialized data. */

#include "c0dcom.h"

#include "ND003A.C"

#include "terrfill.c"
#include "celllook.c"

#define QMAJIK_SEGMENT 0x0d01
#define QMAJIK_PART 1
#include "leaves.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#include "itemname.c"

#include "ND003B.C"

#define value_record row_value_record
#define map_cell row_map_cell
#define map_row row_map_row
#define flag_record row_flag_record
#define pointer_flags row_pointer_flags
#define map_grid row_map_grid
#include "lr0d01.c"
#undef map_grid
#undef pointer_flags
#undef flag_record
#undef map_row
#undef map_cell
#undef value_record

#include "mapglyph.c"
#include "partyall.c"
#include "reaction.c"
