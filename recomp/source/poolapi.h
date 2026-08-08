#ifndef QMAJIK_POOLAPI_H
#define QMAJIK_POOLAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for pool allocation and intrusive lists. */
int free_record_chain();
int melee_apply_hit_damage();
int rebuild_related_references QMAJIK_CALL_PARAMS((void));
int reclaim_freed_records();
int reclaim_released_creatures();
int reclaim_released_items();
int release_creature_record QMAJIK_CALL_PARAMS((qmajik_actor far *record));
int release_item_chain();
int release_pointer_bundle QMAJIK_CALL_PARAMS((
    qmajik_equipment_slots far *bundle));
int remove_stale_holders QMAJIK_CALL_PARAMS((qmajik_holder_record far * far *head));
int unlink_node_from_tail_order();
qmajik_actor far *allocate_creature_record QMAJIK_CALL_PARAMS((void));
qmajik_effect_record far * allocate_pool_record();
qmajik_holder_record far * take_holder_of_record();
qmajik_holder_record far *take_holder_of_creature( qmajik_holder_record far * far *head, void far *key);
qmajik_holder_record far *take_holder_of_item( qmajik_holder_record far * far *head, void far *key);
qmajik_item far *allocate_item_record QMAJIK_CALL_PARAMS((void));
qmajik_equipment_slots far *allocate_equipment_slots QMAJIK_CALL_PARAMS((void));

#endif
