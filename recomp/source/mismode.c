#include "qapi.h"
#include "actors.h"
#include "gstate.h"

/* Select one of the three mutually exclusive low state bits, clearing
   the other two (image 0x33709; catalog SET_STATE). */
int set_record_state(qmajik_actor far *record, int mode)
{
    switch (mode) {
    case 1:
        record->state_flags |= 1;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        break;
    case 2:
        record->state_flags |= 2;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        break;
    case 4:
        record->state_flags |= 4;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        record->state_flags &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        break;
    default:
        return 0;
    }
    return 0;
}
