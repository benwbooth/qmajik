#include "gstate.h"
/* Original innate and uppercase-I invocation translation unit. */

#define QMAJIK_INVOKE_TRANSLATION_UNIT
#define current_actor \
    (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#include "invoke.c"
#include "actioniu.c"
#undef invoke_handlers
#undef current_actor
