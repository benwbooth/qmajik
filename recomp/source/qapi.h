#ifndef QMAJIK_QAPI_H
#define QMAJIK_QAPI_H

#ifdef QMAJIK_MODERN
#include "../modern/qmajik_modern.h"
#endif

#include "dataapi.h"

/* One declaration owner per recovered function.  The subsystem
   split follows the nineteen exact Turbo C link units.  Old-style
   declarations are retained here only where the recovered ABI needs
   default promotions or word-level far-pointer calls. */
#if defined(__clang__) || !defined(QMAJIK_TURBO_CALL_HEADER)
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
#else
#include QMAJIK_TURBO_CALL_HEADER
#endif

#endif
