#include "gstate.h"
/* Spirit-removal action recovered from MAJIK.EXE. */

struct spirit_entry;

extern void far *find_record_by_kind();
extern int detach_and_free_effect();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char spirit_removed_message[] =
    "you see a dark cloud dissipate";
static char spirit_missing_message[] = "no spirit is found";
#endif

/* Strip the actor's spirit effect when it has one - "you see
   a dark cloud dissipate" - or report that none is found. */
int remove_spirit(qmajik_actor far *actor)
{
    struct spirit_entry far *entry;

    if ((entry = find_record_by_kind(actor->effects,
                                     QMAJIK_EFFECT_SPIRIT)) != 0) {
        detach_and_free_effect(actor, entry);
        write_message_line(spirit_removed_message);
    } else {
        write_message_line(spirit_missing_message);
    }
    return 1;
}
