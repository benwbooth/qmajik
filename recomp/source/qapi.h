#ifndef QMAJIK_QAPI_H
#define QMAJIK_QAPI_H

#ifdef QMAJIK_MODERN
#include "../modern/qmajik_modern.h"
#endif

#include "dataapi.h"

/* One declaration owner per recovered function.  The subsystem split follows
   the nineteen exact Turbo C link units.  The native ABI bridge uses 16-bit
   integer parameters; calls between recovered units intentionally retain C89
   default promotions, as the original compiler did. */
#ifdef QMAJIK_MODERN
#include "../modern/qmajik_modern_declaration_names.h"
#include QMAJIK_TURBO_CALL_HEADER
#include "../modern/qmajik_modern_declaration_cleanup.h"
#elif defined(__clang__) || !defined(QMAJIK_TURBO_CALL_HEADER)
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

#ifdef QMAJIK_MODERN
#include "../modern/qmajik_modern_aliases.h"
#endif

#include "qplatform.h"

#endif
