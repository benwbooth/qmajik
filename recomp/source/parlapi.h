#ifndef QMAJIK_PARLAPI_H
#define QMAJIK_PARLAPI_H

#include "apitypes.h"

/* Canonical C89 declarations for parley and exchange. */
int allocate_shared_far_buffer QMAJIK_CALL_PARAMS((void));
int attack_speed_tier();
int collect_party();
int detach_party_for_transit QMAJIK_CALL_PARAMS((void));
int effective_seeing();
int find_name_template_by_letter QMAJIK_CALL_PARAMS((char command));
int gather_square_records(qmajik_holder_record far * far *holder_head, qmajik_holder_record far * far *output, qmajik_actor far *owner);
int give_parley_change QMAJIK_CALL_PARAMS((struct change_actor far *actor, int amount));
int pad_line_to_forty QMAJIK_CALL_PARAMS((char far *text));
int place_near_actor(qmajik_actor far *actor, void far *payload);
int prepend_node();
int replant_party();
int resolve_actor_attack();
int run_to_hit_handlers(void far *record, qmajik_item far *owner, int base_to_hit);
int unlink_node_from();
qmajik_item far *exchange_object QMAJIK_CALL_PARAMS((qmajik_actor far *source, qmajik_actor far *recipient));
unsigned long appraise_item QMAJIK_CALL_PARAMS(( qmajik_actor far *actor, qmajik_item far *object));

#endif
