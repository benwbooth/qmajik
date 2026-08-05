#define QMAJIK_TURBO_CALL_HEADER "itccall.h"
#include "qconst.h"
/* Item-selection, movement, and invocation commands (segment C1BBC). */

#define QMAJIK_FAR_STRING_IMPLEMENTATION 1
#define QMAJIK_ITEM_COMMAND_DATA_OWNER 1
#include "ITCMDATA.C"

#include "objsel.c"
#include "menupick.c"
#include "movall.c"

#include "invokall.c"
