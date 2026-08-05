/* Original targeting, movement, food, and quaff translation unit. */

#define QMAJIK_MOVE_TRANSLATION_UNIT
#define QMAJIK_FAR_STRING_IMPLEMENTATION 1

#include "targpick.c"

#include "alplace.c"

#include "feed.c"
#include "foodfx.c"
#include "fungus.c"
#include "pool.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_ITEM_COMMANDS
#include "coreutil.c"
#undef QMAJIK_SEGMENT

#include "actorval.c"

#include "wandmove.c"

#include "linkmove.c"
#include "reccount.c"

/* quaff.c's text helpers are the unit's own strcpy/strcat. */
#define copy_text strcpy
#define append_text strcat
#include "quaff.c"
#undef append_text
#undef copy_text

