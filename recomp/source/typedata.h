#ifndef QMAJIK_TYPE_DATA_H
#define QMAJIK_TYPE_DATA_H

#include "qconst.h"

/* One 33-byte entry in the master action/effect catalog. */
typedef struct master_variant_catalog_entry {
    unsigned char entry_header[5];
    char far *name;
    unsigned char handlers_and_flags[18];
    char far *secondary_text;
    unsigned char entry_tail[2];
} master_variant_catalog_entry;

/* typedata.c is the sole storage owner.  The near qualifier is part of the
   recovered Turbo C ABI: the type-system code addresses this segment through
   16-bit offsets even under the huge memory model. */
extern master_variant_catalog_entry near
    master_variant_table[QMAJIK_MASTER_VARIANT_COUNT];
extern unsigned char near master_variant_table_end;

/* Stable bases for the catalog and the data that follows it.  These do not
   depend on the compiler emitting a separate end-marker symbol adjacent to
   the table. */
#define QMAJIK_MASTER_VARIANT_BYTES \
    ((unsigned char near *)master_variant_table)

#endif
