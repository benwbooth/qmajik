#include "qapi.h"
#include "items.h"
/* Linked object-record cloning recovered from MAJIK.EXE. */

#ifndef __clang__
extern qmajik_item far *allocate_item_record(void);
#endif
#ifndef __clang__
extern qmajik_pool_record far *allocate_pool_record(void);
#endif

/* Duplicate an item record and its whole effect chain. Every item field
   is copied; the copied effects are prepended one by one, so the clone's
   chain comes out in reverse order. The clone starts unlinked. */
void far *clone_object_record(source)
qmajik_item far *source;
{
    qmajik_item far *copy;
    qmajik_pool_record far *source_detail;
    qmajik_pool_record far *copy_detail;

    copy = allocate_item_record();
    copy->next = 0;
    copy->previous = 0;
    copy->level = source->level;
    copy->quality = source->quality;
    copy->appearance = source->appearance;
    copy->grade = source->grade;
    copy->row = source->row;
    copy->column = source->column;
    copy->variant = source->variant;
    copy->flags = source->flags;
    copy->kind = source->kind;
    copy->item_class = source->item_class;

    source_detail = source->effects;
    while (source_detail != 0) {
        copy_detail = allocate_pool_record();
        copy_detail->next = copy->effects;
        if (copy->effects != 0)
            copy_detail->next->previous = copy_detail;
        copy->effects = copy_detail;
        copy_detail->previous = 0;
        copy_detail->kind = source_detail->kind;
        copy_detail->handler = source_detail->handler;
        copy_detail->flags = source_detail->flags;
        copy_detail->tag = source_detail->tag;
        copy_detail->strength = source_detail->strength;
        copy_detail->magnitude = source_detail->magnitude;
        source_detail = source_detail->next;
    }
    return copy;
}
