#define QMAJIK_TURBO_CALL_HEADER "efxcall.h"
#include "qconst.h"
/* Targeted effect and commanded-creature actions (segment C254C). */

#include "touchfx.c"
#include "uncurse.c"
#define source_record curse_source_record
#include "cursefx.c"
#undef source_record

/* ---- next historical module of the C254C0 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_EFFECT_ACTIONS
#include "actutil.c"

/* ---- next historical module of the C254C0 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Contiguous C254C run spanning the original C254B and FS254C code. */

#include "reltarg.c"
#include "trapmiss.c"

/* ---- next historical module of the C254C0 translation unit ---- */
#undef QMAJIK_SEGMENT
#undef QMAJIK_PART

/* Contiguous late C254C run recovered as one Turbo C translation unit. */

#include "telfocus.c"
#include "faritem.c"
