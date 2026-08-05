#include "records.h"
#include "effects.h"
#include "gstate.h"
/* Adjacent coordinate/effect wrappers recovered from MAJIK.EXE. */

/* Effect-record view (catalog 1); the magnitude word is the amount. */
/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the amount divisor is read here. */
#ifndef QMAJIK_EFFECT_TRANSLATION_UNIT
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#else
extern qmajik_action_definition master_variant_table[];
#define QMAJIK_TYPE_BYTES master_variant_table
#endif
#endif
extern int apply_bounded_area();
extern int spread_map_effect();

/* Spread the effect around the item's square with radius amount over
   the variant's divisor, plus one. */
int apply_effect_at_compact_position(qmajik_item far *position,
                                     qmajik_pool_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->magnitude /
                ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                    [effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor +
            1,
        position->row, position->column);
    return 0;
}

/* Spread a map effect at the creature's square; the effect record's far
   pointer arrives as its two words and spread_map_effect reassembles it
   on the stack. */
int apply_pair_at_actor_position(qmajik_actor far *actor,
                                 int record_offset, int record_segment)
{
    spread_map_effect(record_offset, record_segment,
                      actor->row, actor->column);
    return 1;
}

/* Spread the effect around the creature's square with radius amount
   over the variant's divisor, plus one. */
int apply_effect_at_actor_position(qmajik_actor far *actor,
                                   qmajik_pool_record far *effect)
{
    apply_bounded_area(
        effect,
        effect->magnitude /
                ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
                    [effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].amount_divisor +
            1,
        actor->row, actor->column);
    return 1;
}

/* Spread a map effect at the item's square; the effect record's far
   pointer arrives as its two words. */
int apply_pair_at_compact_position(qmajik_item far *position,
                                   int record_offset, int record_segment)
{
    spread_map_effect(record_offset, record_segment,
                      position->row, position->column);
    return 0;
}
