#ifndef QMAJIK_UNLINK_INTERNALS_H
#define QMAJIK_UNLINK_INTERNALS_H

#include "qapi.h"
#include "actors.h"

typedef qmajik_item unlink_item;

#define unlink_definition_groups \
    item_catalog.class_tables

typedef qmajik_item object_run_owner;
typedef qmajik_effect_record object_run_node;

#define free_object_run free_record_chain

#endif
