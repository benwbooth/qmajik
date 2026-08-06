#ifndef QMAJIK_PARLEY_RUNTIME_DATA_H
#define QMAJIK_PARLEY_RUNTIME_DATA_H

#include "actors.h"

typedef union parley_party_slot_storage {
    qmajik_link_node far *source_records[QMAJIK_PARTY_SLOT_COUNT];
    qmajik_actor far *related_results[QMAJIK_PARTY_SLOT_COUNT];
} parley_party_slot_storage;

extern unsigned int shared_far_buffer_size;
extern void far *shared_far_buffer;
extern void far *shared_far_buffer_cursor;
extern int shared_far_buffer_ready;
extern qmajik_holder_record far *first_source_head;
extern qmajik_link_node far *second_source_head;
extern parley_party_slot_storage parley_party_slots;

#define parley_source_records parley_party_slots.source_records
#define parley_related_results parley_party_slots.related_results

#endif
