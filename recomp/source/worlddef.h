#ifndef QMAJIK_ITEM_FACTORY_COMMON_H
#define QMAJIK_ITEM_FACTORY_COMMON_H

#include "gstate.h"
#include "items.h"

/* Shared externs and data anchors for the C0D item-factory units,
   recovered from MAJIK.EXE.  item_factory_data_base rebases the factory
   data block so historical offsets (which start ten bytes before
   item_definition_data) still fit. */

#define QMAJIK_ITEM_DEFINITION_DATA_OWNER 1
#define QMAJIK_ITEM_DEFINITION_DATA_EXTERN_ONLY
#include "ITEMDEFS.C"
#undef QMAJIK_ITEM_DEFINITION_DATA_EXTERN_ONLY
#define item_factory_data_base \
    (*(struct item_definition_data_layout near *)((unsigned char near *)&item_definition_data - 10))

extern unsigned char floor_list_table;
extern unsigned char master_variant_table_end;
extern char far relocate_blocked_text[];
/* manufacture_item returns the common item-record layout.  Individual
   fragments overlay narrower views when they only consume a few fields. */
extern char less_tired_message[];

#endif

