#define QMAJIK_TURBO_CALL_HEADER "cmdcall.h"
#include "qconst.h"
/* Player command dispatch and action implementations (segment C1721). */

#define QMAJIK_COMMAND_DATA_OWNER 1
#include "CMDDATA.C"

#include "castsel.c"
#include "cmduse.c"
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
#include "dircmds.c"
#include "pickup.c"
#include "throwitm.c"
#include "itemhit.c"

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMMAND_SYSTEM
#include "actutil.c"
#undef QMAJIK_SEGMENT

#define QMAJIK_COMMAND_DATA_OWNER 1

#include "shield.c"
#include "namecmd.c"
#include "nameacts.c"
