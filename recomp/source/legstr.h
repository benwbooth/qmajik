#ifndef QMAJIK_LEGACY_STRING_H
#define QMAJIK_LEGACY_STRING_H

/* The recovered game supplies far-string routines whose definition signatures
   return int.  Turbo C callers historically used its library-compatible
   declarations; host analysis uses the standard declarations.  Keeping this
   compiler/definition boundary here avoids repeating it in every API header. */
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strcat(char far *destination, char far *source);
int strcpy(char far *destination, char far *source);
#else
#ifdef __clang__
#include <string.h>
#else
char far *strcat(char far *destination, const char far *source);
char far *strcpy(char far *destination, const char far *source);
#endif
#endif

#endif
