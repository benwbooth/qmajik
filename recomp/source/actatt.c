#include "qapi.h"
#include "actors.h"
/* Actor attachment creation recovered from MAJIK.EXE. */

#ifndef QMAJIK_ITEM_EFFECT_TRANSLATION_UNIT
#ifndef __clang__
extern void attach_record_to_actor(qmajik_actor far *actor,
                                   void far *record);
#endif
#endif

/* Build a bare effect record of the given kind whose magnitude is the
   creature's level, apply it to the creature (attach_record_to_actor is
   apply_definition_effect in the item TU), then free it again.  Gone
   creatures (state 0x80) are skipped. */
int create_actor_attachment(qmajik_actor far *actor, int kind)
{
    void far *record;

    if (actor->state_flags & QMAJIK_CREATURE_GONE)
        return 1;

    record = make_record(kind, 0,
                                actor->level, 0, 0);
    attach_record_to_actor(actor, record);
    free_record_chain(record);
    return 0;
}
