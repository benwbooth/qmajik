#ifndef QMAJIK_LEGACY_IO_H
#define QMAJIK_LEGACY_IO_H

/* Turbo C's recovered translation units used an unprototyped declaration.
   Host analysis needs the standard C declaration so independently parsed
   fragments do not conflict with a system header included by a neighbour. */
#ifdef __clang__
#include <stdio.h>
#else
extern int sprintf();
#endif

#endif
