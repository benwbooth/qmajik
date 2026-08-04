/* Original actor awareness and visibility translation unit. */

#define QMAJIK_ACTOR_PREP_TRANSLATION_UNIT
#include "notice.c"
#include "actorsee.c"
#include "pathchk.c"
#define actor_record actprep_actor_record
#include "actprep.c"
#undef actor_record
