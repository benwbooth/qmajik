#include "qapi.h"
#include "qconst.h"
#include "records.h"
/* Three-record curse-effect construction recovered from MAJIK.EXE. */

enum curse_construction_rule {
    QMAJIK_CURSE_MARK_HANDLER = 125,
    QMAJIK_CURSE_STRENGTH_DIVISOR = 5,
    QMAJIK_CURSE_SEEING_MULTIPLIER = 5,
    QMAJIK_CURSE_PENALTY_BASE = 1
};

/* Created-record view up to the flags word the event pump reads. */
#ifndef __clang__
extern qmajik_pool_record far *prepend_contents_record(
    void far *owner, int kind, int zero, int amount, int type,
    int class_value);
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif

/* Build a curse on the owner: a curse mark at the head of its chain,
   then negative strength and seeing modifiers chained after it, spelled
   magnitude * -5 / 5 - 1 exactly as recovered. Creator arguments run
   (owner,) kind, strength, magnitude, tag, handler. */
int create_curse_effects(void far *owner,
                         qmajik_effect_record far *source)
{
    qmajik_pool_record far *middle_effect;
    qmajik_pool_record far *outer_effect;

    outer_effect = prepend_contents_record(
        owner, QMAJIK_EFFECT_ACTOR_CURSE, 0, source->magnitude,
        QMAJIK_TAG_ON_PICK_UP, QMAJIK_CURSE_MARK_HANDLER);
    outer_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    middle_effect = (qmajik_pool_record far *)make_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0,
        source->magnitude * -1 / QMAJIK_CURSE_STRENGTH_DIVISOR -
            QMAJIK_CURSE_PENALTY_BASE,
        QMAJIK_TAG_STRENGTH, QMAJIK_HANDLER_NONE);
    insert_node_after(outer_effect, middle_effect);
    middle_effect->flags = QMAJIK_RECORD_RUN_CONTINUES;
    outer_effect = (qmajik_pool_record far *)make_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0,
        source->magnitude * -QMAJIK_CURSE_SEEING_MULTIPLIER /
            QMAJIK_CURSE_STRENGTH_DIVISOR - QMAJIK_CURSE_PENALTY_BASE,
        QMAJIK_TAG_SEEING, QMAJIK_HANDLER_NONE);
    insert_node_after(middle_effect, outer_effect);
    return 0;
}
