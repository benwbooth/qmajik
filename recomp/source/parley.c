#include "qapi.h"
#include "actors.h"
/*
 * Parley, appraisal, exchange, and supporting combat logic.
 *
 * The original module used two routines through alternate, ABI-compatible
 * names.  Keeping those aliases inside this translation unit lets Turbo C
 * emit its native PUSH CS / near CALL form without an OMF code slicer.
 */

/* The party slot array: twenty-five far pointers shared by the level
   transition (source_records, srclists.c) and the party collector
   (related_results, partycol.c).  Slot 0 holds the player (newgame.c). */
typedef union parley_party_slot_storage {
    qmajik_link_node far *source_records[QMAJIK_PARTY_SLOT_COUNT];
    qmajik_actor far *related_results[QMAJIK_PARTY_SLOT_COUNT];
} parley_party_slot_storage;

enum parley_storage_layout {
    PARLEY_RESERVED_STATE_BYTES = 400
};

/* Runtime state in the original data-group order. */
void far *shared_far_buffer = 0;           /* shared workspace (bufalloc.c) */
unsigned int shared_far_buffer_size = QMAJIK_INITIAL_FAR_BUFFER_BYTES;
void far *shared_far_buffer_cursor = 0;
static unsigned char parley_reserved_state[PARLEY_RESERVED_STATE_BYTES] = {0};
                                        /* Unreferenced spacer that preserves
                                           the original data-group layout. */
int shared_far_buffer_ready = 0;
qmajik_link_node far *first_source_head = 0;
parley_party_slot_storage parley_party_slots = {{0}};
qmajik_link_node far *second_source_head = 0;

#define QMAJIK_PARLEY_BUFFER_STATE_DEFINED
#define source_records parley_party_slots.source_records
#define related_results parley_party_slots.related_results

#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif

/* Effective "seeing" score: effect 0x410 totalled over the stats byte
   at +0x1a; sight.c turns 100 minus this into its notice threshold. */
int effective_seeing(qmajik_actor far *actor)
{
    register int effective_stealth;

    effective_stealth = actor->stats->stealth;
    effective_stealth = total_actor_effect(
        actor, QMAJIK_TAG_SEEING, effective_stealth);
    return effective_stealth;
}

typedef int (far *parley_effect_handler)(
    int target_offset, int target_segment,
    qmajik_effect_record far *effect, int running_to_hit);

extern unsigned char master_variant_table_end;
/* The handler table at 0x4_E121 (master_variant_table_end + 1584). */
#define effect_handlers \
    ((parley_effect_handler *)(&master_variant_table_end + \
                               QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
#ifndef __clang__
extern void play_sound_effect(qmajik_sound_effect mode);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif

/* Let every kind-0x408 record on the owner's effect chain run its
   handler over the running value, then add a 1..2 roll (3 minus a d2). */
int run_to_hit_handlers(int target_offset, int target_segment,
                        qmajik_pool_record far *owner, int base_to_hit)
{
    qmajik_effect_record far *effect;
    register int adjusted_to_hit;

    adjusted_to_hit = base_to_hit;
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    effect = (qmajik_effect_record far *)owner->contents;
    while (effect != 0) {
        effect = (qmajik_effect_record far *)find_record_by_kind(
            effect, QMAJIK_TAG_TO_HIT_BONUS);
        if (effect == 0)
            break;
        if (effect->handler != 0)
            adjusted_to_hit = effect_handlers[effect->handler](
                target_offset, target_segment, effect, adjusted_to_hit);
        if (effect != 0)
            effect = effect->next;
    }
    return QMAJIK_TO_HIT_BONUS_COMPLEMENT -
           random_below(QMAJIK_TO_HIT_BONUS_ROLL_FACES) +
           adjusted_to_hit;
}

#include "attack.c"
#undef hero

#include "linktier.c"

#define actor_record parley_nearby_actor
#include "nearpos.c"
#undef actor_record

#include "gather.c"

#include "appraise.c"

#include "givechng.c"
#include "partycol.c"
#include "srclists.c"
#include "namefind.c"
#include "exchange.c"

typedef qmajik_link_node parley_list_node;

/* Push a record onto the front of a doubly-linked list. */
int prepend_node(parley_list_node far * far *head,
                 parley_list_node far *record)
{
    record->next = *head;
    record->previous = 0;
    if (*head != 0)
        record->next->previous = record;
    *head = record;
    return 0;
}

/* Unlink a record from a doubly-linked list and clear its links. */
int unlink_node_from(parley_list_node far * far *head,
                     parley_list_node far *record)
{
    if (*head == record)
        *head = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (record->previous != 0)
        record->previous->next = record->next;
    record->previous = 0;
    record->next = 0;
    return 0;
}

#include "bufalloc.c"
