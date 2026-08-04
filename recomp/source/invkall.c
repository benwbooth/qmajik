#include "gstate.h"
/* Original innate and uppercase-I invocation translation unit. */

#define QMAJIK_INVOKE_TRANSLATION_UNIT
/* The hero far pointer at DGROUP+0x143 (0x4_06B3). */
#define current_actor \
    (*(void far * far *)(QMAJIK_GAME_DATA_BASE + 323U))
#include "invoke.c"
#include "actioniu.c"
#undef invoke_handlers
#undef current_actor
