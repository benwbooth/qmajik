#ifndef QMAJIK_QAPI_H
#define QMAJIK_QAPI_H

/* One declaration owner per recovered function.  The subsystem
   split follows the nineteen exact Turbo C link units.  These
   prototypes are an analysis interface: Turbo C retains the exact
   caller-local ABI declarations recovered from the executable. */
#ifdef __clang__
#include "runapi.h"
#include "initapi.h"
#include "mapapi.h"
#include "cellapi.h"
#include "wrldapi.h"
#include "actapi.h"
#include "menuapi.h"
#include "cmdapi.h"
#include "itcapi.h"
#include "typeapi.h"
#include "effapi.h"
#include "efxapi.h"
#include "navapi.h"
#include "cmbtapi.h"
#include "itemapi.h"
#include "poolapi.h"
#include "parlapi.h"
#include "dspapi.h"
#include "statapi.h"
#include "godapi.h"
#endif

/* Some recovered definitions intentionally retain their Turbo C return ABI
   while exposing a more useful result to the analysis-only interface. */
#ifdef __clang__
#define QMAJIK_ATTACH_EFFECT_RETURN qmajik_factory_effect_record far *
#else
#define QMAJIK_ATTACH_EFFECT_RETURN void
#endif

#endif
