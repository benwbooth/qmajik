#ifndef QMAJIK_ITEM_FACTORY_COMMON_H
#define QMAJIK_ITEM_FACTORY_COMMON_H

#include "gstate.h"
#include "items.h"
#include "itemaddr.h"
#include "itmnamed.h"

/* Shared externs and data anchors for the C0D item-factory units,
   recovered from MAJIK.EXE.  item_factory_data_base rebases the factory
   data block so historical offsets (which start ten bytes before
   item_definition_data) still fit. */

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
extern char far relocate_blocked_text[];
/* manufacture_item returns the common item-record layout.  Individual
   fragments overlay narrower views when they only consume a few fields. */
extern char less_tired_message[];

/* Canonical view of the contiguous DOS factory/name range.  qplat.h maps
   the second half to its real C object when compiling for a native host. */
#define item_factory_address(offset)                                   \
    QMAJIK_ITEM_FACTORY_ADDRESS(                                       \
        item_definition_data, item_name_data.item_name_bytes,          \
        (offset), QMAJIK_ITEM_NAME_DATA_OFFSET)

#endif
