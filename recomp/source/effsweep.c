#include "qapi.h"
#include "actors.h"
/* Related-record selection and application recovered from MAJIK.EXE. */


/* The eleven effect kinds stripped by the sweep below. */
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define related_kinds (*(int near (*)[11])((unsigned char near *)&bestiary_data + 13742))
#else
int related_kinds[11];
#endif

/* Strip each of the eleven listed effect kinds from the creature's
   effect chain. */
int apply_all_related_records(qmajik_actor far *owner)
{
    register int index;
    void far *related;

    for (index = 0; index < 11; ++index) {
        if ((related = find_record_by_kind(
                owner->effects, related_kinds[index])) != 0)
            detach_and_free_effect(owner, related);
    }
    return 0;
}
