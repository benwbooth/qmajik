#include "qapi.h"
#include "gstate.h"
/* Halve effect magnitudes and clean holders for expired effects. */

/* Contextual name for the canonical effect being halved. */
typedef qmajik_effect_record halved_effect;

/*
 * Partial item-family view of the effect's bearer; the flags word at
 * +0x10 (0x80 = freed) is all that is read.
 */
typedef qmajik_item halved_item;

/*
 * Partial creature-record view of the effect's bearer; the state flags
 * at +0x2d (0x80 = no longer there) are all that is read.
 */
typedef qmajik_actor halved_creature;

/*
 * A holder record on the list at 0x406A1: the pair of words at +0x0e/+0x10
 * reads as one far pointer to the record it holds (the reclaim sweeps'
 * held_by +0x0e; recomp/NAMING-catalog.md section 2).
 */
typedef qmajik_holder_record holder_record;

#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern holder_record far * far
    take_holder_of_record();
#endif
#ifndef __clang__
extern int far recycle_event(
    holder_record far * far *head,
    holder_record far *record);
#endif
/* 0x406A1: the holders / event-queue list head (GAME_DATA+0x131). */
#define link_head \
    (*(holder_record far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* Halve an effect on an item-family bearer; fallen under two, the run is
   detached and freed.  Answers 1 when the effect is spent or either
   record was already freed. */
int decay_item_effect_magnitude(halved_item far *owner,
                                halved_effect far *node)
{
    if (owner->flags == QMAJIK_RECORD_FREED || node->flags == QMAJIK_RECORD_FREED)
        return 1;
    node->magnitude = node->magnitude / QMAJIK_EFFECT_DECAY_DIVISOR;
    if (node->magnitude < QMAJIK_ITEM_EFFECT_MINIMUM_MAGNITUDE) {
        detach_and_free_object_run(owner, node);
        return 1;
    }
    return 0;
}

/* Halve an effect on a creature; fallen under five, it is removed from the
   creature's chain and every holder record still pointing at it is
   unlinked from the holders list at 0x406A1 (so nothing dangles at the
   reclaimed effect).  Answers 1 when the effect is spent or gone. */
int decay_creature_effect_magnitude(halved_creature far *owner,
                                    halved_effect far *node)
{
    holder_record far *related;

    if ((owner->state_flags & QMAJIK_CREATURE_GONE) != 0 || node->flags == QMAJIK_RECORD_FREED)
        return 1;
    node->magnitude = node->magnitude / QMAJIK_EFFECT_DECAY_DIVISOR;
    if (node->magnitude < QMAJIK_CREATURE_EFFECT_MINIMUM_MAGNITUDE) {
        detach_and_free_effect(owner, node);
        goto find_related;
unlink_related:
        recycle_event(&link_head, related);
find_related:
        related = take_holder_of_record(node);
        if (related != 0)
            goto unlink_related;
        return 1;
    }
    return 0;
}
