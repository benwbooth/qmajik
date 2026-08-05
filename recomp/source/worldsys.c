#define QMAJIK_TURBO_CALL_HEADER "wldcall.h"
#include "qconst.h"
/* World, item-description, party, and reaction systems (segment C0D01). */

#include "worlddef.h"

#include "ITEMDEFS.C"

#include "terrfill.c"
#include "celllook.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_WORLD_SYSTEM
#define QMAJIK_PART QMAJIK_PART_PRIMARY
#include "coreutil.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT

#include "itemname.c"

#include "ITMTEXT.C"

#include "txtrand.c"

#include "mapglyph.c"
#include "partyall.c"
#include "reaction.c"
