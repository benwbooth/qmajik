#ifndef QMAJIK_MODERN_DOS_ABI_H
#define QMAJIK_MODERN_DOS_ABI_H

/*
 * Compile-time ABI bridge for the recovered game sources only.
 *
 * Turbo C's huge model uses a 16-bit int and 32-bit long/far pointer.  The
 * modern build is therefore an i686 executable: long and pointers naturally
 * remain 32-bit, while this final spelling restores the recovered 16-bit int.
 * The build command also reproduces Turbo C's default -a- byte packing.
 * qmajik_modern.h is included first so SDL/libc-facing declarations retain
 * normal host integer types.  The SDL adapter itself is compiled without this
 * header.
 */
#include "qmajik_modern.h"

/* Recovered translation units still contain named spacer objects because
   other modules address the original DGROUP layout from a public anchor.
   Clang normally drops an unreferenced file-static object before assembly,
   which collapses those byte offsets. */
#define static static __attribute__((used))
#define int short

#endif
