#include "invoke.h"
/* Innate and commanded invocation translation unit. */

#define QMAJIK_INVOKE_TRANSLATION_UNIT
/* The hero far pointer at DGROUP+0x143 (0x4_06B3). */
#define current_actor shared_game_state.hero
#include "invoke.c"
#include "invkcmd.c"
#undef invoke_handlers
#undef current_actor
