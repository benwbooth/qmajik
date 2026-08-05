#include "qapi.h"
#include "actors.h"
/* Positioned temporary-record creation recovered from MAJIK.EXE. */

#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect mode);
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int apply_bounded_area();
#endif
#ifndef __clang__
extern void free_record_chain(void far *record);
#endif

/* Broadcast a short-lived kind-0x8092 record (top bit set: the low bits
   index the master variant table) over a radius-12 area around the
   actor's square, then free it again; plays sound-effect mode 0x10
   first.  Called for the noisy visible-actor reactions. */
int create_actor_position_record(qmajik_actor far *actor)
{
    void far *record;

    play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
    record = make_record(QMAJIK_NOISE_EFFECT_KIND, 0,
                         QMAJIK_NOISE_EFFECT_MAGNITUDE, 0, 0);
    apply_bounded_area(record, QMAJIK_NOISE_EFFECT_RADIUS,
                       actor->row, actor->column);
    free_record_chain(record);
    return 0;
}
