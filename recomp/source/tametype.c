/* Original monster-taming and type-gated dispatch translation unit. */

#define QMAJIK_TAME_TYPE_TRANSLATION_UNIT
#include "tame.c"
#define actor_record gate_actor_record
#define effect_record gate_effect_record
#include "typegate.c"
#undef effect_record
#undef actor_record
