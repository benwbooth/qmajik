#define QMAJIK_TURBO_CALL_HEADER "actcall.h"
#include "qconst.h"
/* Actor lifecycle and relationship systems (segment C0F48). */

#define QMAJIK_BESTIARY_DATA_OWNER 1
#include "BESTDATA.C"

#define QMAJIK_ITEM_DEFINITION_DATA_EXTERNAL 1
extern unsigned char item_definition_data;

#include "actorall.c"

#define related_owner applied_related_owner
#define find_related_record find_applied_related_record
#include "effsweep.c"
#undef find_related_record
#undef related_owner
