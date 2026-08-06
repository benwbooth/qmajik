#ifndef QMAJIK_LEGACY_STRING_LENGTH_H
#define QMAJIK_LEGACY_STRING_LENGTH_H

/* Length is split from legstr.h because the map unit's recovered caller used
   the definition's int return type instead of Turbo C's library declaration. */
#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION
int strlen QMAJIK_CALL_PARAMS((char far *text));
#else
#ifdef __clang__
#include <string.h>
#else
unsigned int strlen(const char far *text);
#endif
#endif

#endif
