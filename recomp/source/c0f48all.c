/* Historical C0F48 code and data translation unit. */

#define QMAJIK_NATIVE_DATA_C0F48 1
#include "N004.C"

#define QMAJIK_NATIVE_DATA_C0D_EXTERNAL 1
extern unsigned char nd003a;

#include "actorall.c"

#define related_owner applied_related_owner
#define find_related_record find_applied_related_record
#include "related.c"
#undef find_related_record
#undef related_owner
