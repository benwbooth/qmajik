#ifndef QMAJIK_ITEM_FACTORY_COMMON_H
#define QMAJIK_ITEM_FACTORY_COMMON_H

#include "gstate.h"
#include "items.h"
#include "itemaddr.h"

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

#endif

