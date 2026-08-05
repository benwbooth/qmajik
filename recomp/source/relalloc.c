#include "qapi.h"
#include "poolmem.h"
/* Equipment-slot pointer-bundle allocator recovered from MAJIK.EXE. */
static char pointer_bundle_allocation_message[] = "get_equip1";
char saved_bundle_overflow_message[] = "fe1";

/* Hand out a cleared sixteen-slot equipment bundle (sixteen far
   pointers, 64 bytes): reuse the newest entry of the saved-bundle
   stack when one is parked there, otherwise take fresh pool bytes
   ("get_equip1" on exhaustion). */
void far * far *allocate_equipment_slots(void)
{
    void far * far *allocated_bundle;
    void far * far *bundle;

    if (saved_bundle_count != 0) {
        allocated_bundle = (void far * far *)saved_bundles[saved_bundle_count];
        saved_bundles[saved_bundle_count] = 0;
        --saved_bundle_count;
    } else {
        if ((allocated_bundle = (void far * far *)allocate_from_pool(
                QMAJIK_EQUIPMENT_BUNDLE_BYTES)) == 0)
            report_cell_group_failure(pointer_bundle_allocation_message);
    }
    bundle = allocated_bundle;
    bundle[0] = 0;
    bundle[1] = 0;
    bundle[2] = 0;
    bundle[3] = 0;
    bundle[4] = 0;
    bundle[5] = 0;
    bundle[6] = 0;
    bundle[7] = 0;
    bundle[8] = 0;
    bundle[9] = 0;
    bundle[10] = 0;
    bundle[11] = 0;
    bundle[12] = 0;
    bundle[13] = 0;
    bundle[14] = 0;
    bundle[15] = 0;
    return allocated_bundle;
}
