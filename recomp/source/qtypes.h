#ifndef QMAJIK_FIXED_WIDTH_TYPES_H
#define QMAJIK_FIXED_WIDTH_TYPES_H

/*
 * Fixed-width scalar types shared by the exact Turbo C build and native
 * hosts.  Turbo C 2.01 predates <stdint.h>, but its huge-model scalar widths
 * are known: char is 8 bits, int is 16 bits, and long is 32 bits.
 *
 * Pointers deliberately do not appear here.  Runtime structures retain real
 * typed pointers: four-byte segmented far pointers under Turbo C and native
 * pointers on a modern host.
 */
#ifdef QMAJIK_MODERN
#include <stdint.h>
typedef intptr_t qmajik_pointer_bits;
#else
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int16_t;
typedef unsigned int uint16_t;
typedef long int32_t;
typedef unsigned long uint32_t;
typedef int32_t qmajik_pointer_bits;
#endif

/* These declarations generate no data or code; a compiler with unexpected
   scalar widths fails before it can silently corrupt a recovered layout. */
typedef char qmajik_int8_width_check[sizeof(int8_t) == 1 ? 1 : -1];
typedef char qmajik_uint8_width_check[sizeof(uint8_t) == 1 ? 1 : -1];
typedef char qmajik_int16_width_check[sizeof(int16_t) == 2 ? 1 : -1];
typedef char qmajik_uint16_width_check[sizeof(uint16_t) == 2 ? 1 : -1];
typedef char qmajik_int32_width_check[sizeof(int32_t) == 4 ? 1 : -1];
typedef char qmajik_uint32_width_check[sizeof(uint32_t) == 4 ? 1 : -1];

#endif
