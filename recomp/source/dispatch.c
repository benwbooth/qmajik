#include "qapi.h"
#include "effects.h"
#include "gstate.h"
/* Linked effect-handler dispatch recovered from MAJIK.EXE. */

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the handler word is read here. */
typedef int (far *effect_handler)(int record_offset, int record_segment,
                                  qmajik_pool_record far *effect,
                                  int running_to_hit);

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + \
                            QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#endif
typedef int (far *kind_handler)(void far *context,
                                qmajik_pool_record far *node);
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define kind_descriptors ((qmajik_action_definition near *)QMAJIK_TYPE_BYTES)
#define kind_handlers ((kind_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
qmajik_action_definition kind_descriptors[1];
kind_handler kind_handlers[1];
#endif
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect mode);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Dispatch a record to its variant's handler (+0x0d of the 33-byte
   entry its kind selects), passing the acting creature in place of the
   caller's first argument. */
int dispatch_kind_descriptor(void far *source_context,
                             qmajik_pool_record far *node)
{
    kind_handlers[kind_descriptors[
        node->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK].handler](
        shared_game_state.focus_actor, node);
    return 1;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Walk the owner's effect chain for kind-0x408 (to-hit family) records,
   letting each one's handler adjust the running value; the two leading
   words — a far record pointer split in half — pass through untouched.
   Plays sound-effect mode 4 first and adds a final 1d2 to the total. */
int run_to_hit_handlers(int record_offset, int record_segment,
                        qmajik_item far *owner, int base_to_hit)
{
    qmajik_pool_record far *effect;
    register int adjusted_to_hit;

    adjusted_to_hit = base_to_hit;
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    effect = owner->effects;
    while (effect != 0) {
        effect = find_record_by_kind(effect, QMAJIK_TAG_TO_HIT_BONUS);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            adjusted_to_hit = effect_handlers[effect->handler](
                record_offset, record_segment, effect, adjusted_to_hit);
        if (effect != 0)
            effect = effect->next;
    }
    return QMAJIK_TO_HIT_BONUS_COMPLEMENT -
           random_below(QMAJIK_TO_HIT_BONUS_ROLL_FACES) +
           adjusted_to_hit;
}
#endif
