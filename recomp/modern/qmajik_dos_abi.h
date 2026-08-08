#ifndef QMAJIK_MODERN_DOS_ABI_H
#define QMAJIK_MODERN_DOS_ABI_H

/*
 * Compile-time ABI bridge for the recovered game sources only.
 *
 * Turbo C's huge model uses a 16-bit int.  Recovered scalar fields retain
 * that width on the x86-64 build, while semantic pointer fields use ordinary
 * 64-bit host pointers.  The build command also reproduces Turbo C's default
 * -a- byte packing. qmajik_modern.h is included first so SDL/libc-facing
 * declarations retain normal host integer types.  The SDL adapter itself is
 * compiled without this header.
 */
#include "qmajik_modern.h"
#include "../source/qtypes.h"

/* Retain file-static recovered data that is intentionally shared through a
   semantic public catalog rather than referenced in its owning unit. */
#define static static __attribute__((used))
#define int short

#endif
