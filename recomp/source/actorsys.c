#define QMAJIK_TURBO_CALL_HEADER "actcall.h"
#include "qconst.h"
/* Actor lifecycle and relationship systems (segment C0F48). */

#include "BESTDATA.C"

#include "actorall.c"

#define related_owner applied_related_owner
#define find_related_record find_applied_related_record
#include "effsweep.c"
#undef find_related_record
#undef related_owner
