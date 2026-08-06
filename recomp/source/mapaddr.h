#ifndef QMAJIK_MAP_RUNTIME_ADDRESS_H
#define QMAJIK_MAP_RUNTIME_ADDRESS_H

/* Some other Turbo C units consume the map block only as a byte-addressed
   linker anchor.  Keeping that historical declaration in one header
   preserves their original relocation encoding.  The owning map unit uses
   maprdata.h for the complete serialized layout. */
extern unsigned char map_runtime_data;

#endif
