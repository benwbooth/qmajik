#include "qapi.h"
#include "gstate.h"
/* Type-gated actor effect dispatch recovered from MAJIK.EXE. */

enum type_gate_definition_layout {
    TYPE_GATE_DEFINITION_PREFIX_BYTES = 23,
    TYPE_GATE_DEFINITION_TAIL_BYTES = 6
};

/* Handler-specific view of one master definition. The creature kind and
   optional variant occupy bytes that other definition families interpret
   differently, so this narrow overlay intentionally remains private. */
struct type_definition {
    char ring_expiry_fields[TYPE_GATE_DEFINITION_PREFIX_BYTES];
    unsigned int creature_kind;     /* +0x17 creature kind the effect applies to */
    int creature_variant;           /* +0x19 required variant; negative accepts any */
    char expiry_tail[TYPE_GATE_DEFINITION_TAIL_BYTES];
};

extern struct type_definition far master_variant_table[];
#ifdef QMAJIK_TAME_TYPE_TRANSLATION_UNIT
#define apply_type_matched_effect tame_monster
#else
#ifndef __clang__
extern void apply_type_matched_effect(qmajik_actor far *actor,
                                      qmajik_effect_record far *effect);
#endif
#endif

/* Master-table gate: the effect's kind word names a variant entry;
   when the creature's kind index (and variant, if the entry demands
   one) matches, clear modes bit 0x02 -- the flag tame_monster reports
   "no effect" on -- and run the gated action (tame_monster in this
   translation unit). */
int apply_effect_if_type_matches(qmajik_actor far *actor,
                                 qmajik_effect_record far *effect)
{
    register unsigned int entry_index;

    entry_index = effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if ((unsigned int)actor->kind_index == master_variant_table[entry_index].creature_kind &&
        ((master_variant_table[entry_index].creature_variant >= 0 &&
          (unsigned int)actor->variant == master_variant_table[entry_index].creature_variant) ||
         master_variant_table[entry_index].creature_variant < 0)) {
        actor->modes &= QMAJIK_CLEAR_BYTE_BIT_1_MASK;
        apply_type_matched_effect(actor, effect);
    }
    return 1;
}
