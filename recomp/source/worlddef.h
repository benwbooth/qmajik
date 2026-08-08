#ifndef QMAJIK_ITEM_FACTORY_COMMON_H
#define QMAJIK_ITEM_FACTORY_COMMON_H

#include "gstate.h"
#include "items.h"
#include "itemdata.h"
#include "itmnamed.h"
#include "celldata.h"

/* Shared declarations for the world and item-factory subsystem. */

extern char far relocate_blocked_text[];
/* manufacture_item returns the common item-record layout.  Individual
   fragments overlay narrower views when they only consume a few fields. */
extern char less_tired_message[];

#endif
