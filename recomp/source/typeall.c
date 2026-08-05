#define QMAJIK_TURBO_CALL_HEADER "typcall.h"
#include "qconst.h"
/* Historical C1DE8 path, action, and effect translation unit. */

#define QMAJIK_TYPEDATA_INTERNAL

#include "typedata.c"

/*
 * These names belonged to separate source-local namespaces in the recovered
 * fragments.  Keep their declarations distinct while letting the linker
 * resolve each external back to the same historical symbol.
 */
#define byte path_byte
#define item_handler path_item_handler
#include "pathall.c"
#undef item_handler
#undef byte

#include "actapply.c"
#undef apply_actor_groups
#undef apply_object_groups
#undef apply_shared

#include "touch.c"
#undef shared_actor_state

#include "tracefx.c"
#undef trace_actor_table
#undef trace_object_table
#undef trace_graphics
#undef trace_shared
#include "effall.c"
