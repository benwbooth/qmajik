#include "qapi.h"
#include "actors.h"
/* Related-record selection and application recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif

/* The eleven effect kinds stripped by the sweep below. */
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define related_kinds (*(int near (*)[11])((unsigned char near *)&bestiary_data + 13742))
#else
int related_kinds[11];
#endif

/* Strips each of the eleven listed effect kinds from the creature's
   effect chain (the chain pointer is passed as its offset and segment
   words, rebuilding the far pointer on the callee's stack). */
int apply_all_related_records(qmajik_actor far *owner)
{
    register int index;
    void far *related;

    for (index = 0; index < 11; ++index) {
        if ((related = find_record_by_kind(
                                           QMAJIK_FAR_POINTER_WORDS(
                                               owner->effects).offset,
                                           QMAJIK_FAR_POINTER_WORDS(
                                               owner->effects).segment,
                                           related_kinds[index])) != 0)
            detach_and_free_effect(owner, related);
    }
    return 0;
}
