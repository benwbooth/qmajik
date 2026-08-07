#ifndef QMAJIK_APITYPES_H
#define QMAJIK_APITYPES_H

#include "actors.h"
#include "events.h"
#include "itemgen.h"
#include "display.h"
#include "menus.h"
#include "deities.h"
#include "poolmem.h"

/* Clang receives full parameter checking.  Turbo C retains an
   unspecified parameter list where a prototype could change the
   recovered default-promotion and far-pointer calling sequence. */
#if defined(QMAJIK_MODERN) || defined(__clang__)
#define QMAJIK_CALL_PARAMS(parameters) parameters
#define QMAJIK_RECORD_DELTA_RETURN int
#ifdef QMAJIK_MODERN
#define QMAJIK_MAIN_RETURN qmajik_host_int
#else
#define QMAJIK_MAIN_RETURN int
#endif
#define QMAJIK_RETURN_ATTACHED_EFFECT(effect) return (effect)
#define QMAJIK_RETURN_RECORD_DELTA(expression) return (expression)
#else
#define QMAJIK_CALL_PARAMS(parameters) ()
#define QMAJIK_RECORD_DELTA_RETURN void
#define QMAJIK_MAIN_RETURN void
#define QMAJIK_RETURN_ATTACHED_EFFECT(effect)
#define QMAJIK_RETURN_RECORD_DELTA(expression) (expression)
#endif
#define QMAJIK_ATTACH_EFFECT_RETURN qmajik_factory_effect_record far *

/* Tags used by typed interfaces whose full private layouts remain
   in their owning implementation fragments. */
struct change_actor;
struct counted_record;
struct grouped_sequence_record;
struct id_container;
struct pointer_flags;
struct sequence_record;

#endif
