#ifndef QMAJIK_UNLINK_INTERNALS_H
#define QMAJIK_UNLINK_INTERNALS_H

#include "qapi.h"
#include "actors.h"

typedef qmajik_item unlink_item;

extern unsigned char item_definition_data;
#define unlink_definition_groups \
    ((qmajik_item_kind far * far *) \
        (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))

typedef qmajik_pool_record object_run_owner;
typedef qmajik_effect_record object_run_node;

#define free_object_run free_record_chain

#endif
