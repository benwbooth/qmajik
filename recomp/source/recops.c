#include "qapi.h"
#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

typedef qmajik_actor positioned_record;

#ifndef __clang__
extern int direction_from_delta();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
#ifdef __clang__
#define QMAJIK_RECORD_DELTA_RETURN int
#else
#define QMAJIK_RECORD_DELTA_RETURN void
#endif
QMAJIK_RECORD_DELTA_RETURN apply_record_delta(
    positioned_record far *from, positioned_record far *to)
{
#ifdef __clang__
    return direction_from_delta(
        (unsigned)to->row - (unsigned)from->row,
        (unsigned)to->column - (unsigned)from->column);
#else
    direction_from_delta((unsigned)to->row - (unsigned)from->row,
                         (unsigned)to->column - (unsigned)from->column);
#endif
}
#undef QMAJIK_RECORD_DELTA_RETURN
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};

#ifndef __clang__
extern void far *allocate_pool_record();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

typedef qmajik_actor targeted_record;

#ifndef __clang__
extern int total_actor_effect();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Contextual name for the canonical value-carrying effect. */
typedef qmajik_effect_record value_record;

#ifndef __clang__
extern void far *attach_item_effect();
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#ifndef __clang__
extern void dispatch_item_action(void far *record, int item_offset,
                                 int item_segment);
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach an item-use action effect carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         value_record far *record)
{
    attach_item_effect(
        owner, QMAJIK_EFFECT_ITEM_USE_ACTION, 0, record->magnitude,
        QMAJIK_TAG_ITEM_USE, QMAJIK_HANDLER_ITEM_USE_ACTION);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(int target_offset,
                                 int target_segment,
                                 int item_offset, int item_segment)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
                         item_offset, item_segment);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
#ifndef __clang__
extern void dispatch_item_action(void far *record, int item_offset,
                                 int item_segment);
#endif

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(int target_offset,
                                     int target_segment,
                                     int item_offset, int item_segment)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
                         item_offset, item_segment);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
#ifndef __clang__
extern void dispatch_item_action(void far *record, int item_offset,
                                 int item_segment);
#endif
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(int target_offset,
                                 int target_segment,
                                 int item_offset, int item_segment)
{
    dispatch_item_action(acting_creature, item_offset, item_segment);
    return 0;
}
#undef acting_creature
#endif

#ifndef __clang__
extern void far * prepend_effect_record();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
enum guarded_effect_rule {
    GUARDED_EFFECT_MASTER_INDEX = 20
};

/* Unless the creature is gone, attach master variant 20 with the
   pre-action tag and guarded-effect handler, carrying the source record's
   magnitude. */
int apply_guarded_effect(qmajik_actor far *record,
                         value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(
        record, QMAJIK_MASTER_VARIANT_KIND(GUARDED_EFFECT_MASTER_INDEX), 0,
        source_effect->magnitude, QMAJIK_TAG_PRE_ACTION_PHASE,
        QMAJIK_HANDLER_GUARDED_EFFECT);
    return 0;
}
#endif
