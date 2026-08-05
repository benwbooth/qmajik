#include "qapi.h"
#include "items.h"
/* Effect halving with quality spill-over recovered from MAJIK.EXE. */

enum qmajik_effect_halving_rule {
    QMAJIK_SPENT_EFFECT_MAXIMUM = 2,
    QMAJIK_QUALITY_DAMAGE_ROLL_FACES = 10,
    QMAJIK_QUALITY_DAMAGE_ROLL_LIMIT = 4
};

#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void handle_negative_source_value(qmajik_item far *source,
                                         qmajik_effect_record far *target);
#endif
#endif

/* Halve an effect on an item-family bearer; spent (half <= 2) it is
   detached and freed.  Otherwise the bearer's quality sometimes absorbs
   the half -- the follow-up (record destruction in this unit) would then
   finish a ruined bearer, though quality's unsigned type keeps that guard
   from ever firing (as recovered).  Answers 1 when either record is gone. */
int halve_target_record(qmajik_item far *source,
                        qmajik_effect_record far *target)
{
    int half;

    if (source->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (target->flags == QMAJIK_RECORD_FREED)
        return 1;

    half = target->magnitude / 2;
    if (half <= QMAJIK_SPENT_EFFECT_MAXIMUM) {
        detach_and_free_object_run(source, target);
        return 1;
    }

    target->magnitude = half;
    if (random_below(QMAJIK_QUALITY_DAMAGE_ROLL_FACES) <
        QMAJIK_QUALITY_DAMAGE_ROLL_LIMIT)
        source->quality -= (char)half;
    if (source->quality < 0) {
        handle_negative_source_value(source, target);
        return 1;
    }
    return 0;
}
