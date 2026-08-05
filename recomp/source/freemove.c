#include "qapi.h"
/* Original actor release, chase, and seek/wander translation unit. */

#define QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#include "freeact.c"
#include "aichase.c"
#include "dirmove.c"
