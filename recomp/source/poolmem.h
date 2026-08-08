#ifndef QMAJIK_POOL_MEMORY_H
#define QMAJIK_POOL_MEMORY_H

#include "actors.h"

extern char far *melee_health_messages[];

extern int freed_record_count;
extern int common_allocated_count;
extern qmajik_equipment_slots far *saved_bundles[
    QMAJIK_SAVED_BUNDLE_CAPACITY];
extern int released_item_count;
extern int item_record_allocated_count;
extern int released_creature_count;
extern int large_record_allocated_count;
extern qmajik_effect_record far *spare_record_head;
extern qmajik_item far *spare_item_head;
extern int saved_bundle_count;
extern char saved_bundle_overflow_message[];
extern qmajik_effect_record far *freed_record_head;
extern qmajik_item far *released_item_head;
extern qmajik_actor far *spare_creature_head;
extern qmajik_actor far *released_creature_head;
extern int spare_record_count;
extern int spare_item_count;
extern int spare_creature_count;

#endif
