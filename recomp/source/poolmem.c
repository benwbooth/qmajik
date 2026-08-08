#define QMAJIK_TURBO_CALL_HEADER "polcall.h"
#include "qapi.h"
#include "qconst.h"
#include "poolmem.h"
/* Record-pool allocation, release, and reclaim translation unit (C337F),
   recovered from MAJIK.EXE.  This block owns the pool allocators, the
   release paths, and the reclaim sweeps (nd014 segment, catalog 2). */


extern char health_mortally_injured_message[];
extern char health_slightly_hurt_message[];
extern char health_badly_damaged_message[];
extern char health_wounded_message[];
extern char health_seriously_wounded_message[];
extern char health_severely_injured_message[];

char far *melee_health_messages[] = {
    health_mortally_injured_message,
    health_slightly_hurt_message,
    health_badly_damaged_message,
    health_wounded_message,
    health_seriously_wounded_message,
    health_severely_injured_message
};

/* Shared allocator and recycler state in its original data-group order
   (flat addresses per NAMING-catalog.md section 2). */
int freed_record_count = 0;                  /* 0x5_13CE records on the free list */
int common_allocated_count = 0;         /* 0x5_13D0 plain records ever made */
void far *saved_bundles[QMAJIK_SAVED_BUNDLE_CAPACITY] = {0};     /* 0x5_13D2 parked equipment-slot bundles */
int released_item_count = 0;              /* 0x5_1562 released item/owner records */
int item_record_allocated_count = 0;      /* 0x5_1564 item/owner records ever made */
int released_creature_count = 0;           /* 0x5_1566 released creature records */
int large_record_allocated_count = 0;   /* 0x5_1568 creature records ever made */
static long allocator_state_reserved = 0L; /* 0x5_156A no reader found */
qmajik_effect_record far *spare_record_head = 0;    /* 0x5_156E spare plain records */
qmajik_item far *spare_item_head = 0; /* 0x5_1572 spare item/owner records */
int saved_bundle_count = 0;             /* 0x5_1576 top of the saved-bundle stack */
qmajik_effect_record far *freed_record_head = 0;       /* 0x5_1578 the freed-record list */
qmajik_item far *released_item_head = 0; /* 0x5_157C released item/owner records */
qmajik_actor far *spare_creature_head = 0; /* 0x5_1580 spare creatures */
qmajik_actor far *released_creature_head = 0; /* 0x5_1584 released creatures */
int spare_record_count = 0;              /* 0x5_1588 spare plain records */
int spare_item_count = 0;           /* 0x5_158A spare item/owner records */
int spare_creature_count = 0;        /* 0x5_158C spare creatures */

/* ===== Begin inlined source: nalloc.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* Plain 20-byte pool-record allocator recovered from MAJIK.EXE. */

/*
 * A bare pool record: the shared intrusive header and six payload words
 * (recomp/NAMING.md), twenty bytes in all, every word cleared on
 * allocation.  The free list is the spare-record list at 0x5_156E
 * (catalog 2), refilled by the reclaim sweep before touching the heap.
 */
char common_allocation_message[] = "get_attrib";

/* Hand out a cleared 20-byte pool record: pop the spare list, running
   the unreferenced-record sweep when it is empty, and only then ask the
   pool heap for fresh bytes ("get_attrib" on exhaustion). */
qmajik_effect_record far *allocate_pool_record(void)
{
    qmajik_effect_record far *allocated_record;
    qmajik_effect_record far *record;

    if (spare_record_head == 0) {
        reclaim_freed_records();
        if (spare_record_head == 0)
            goto allocate;
    }
    allocated_record = spare_record_head;
    spare_record_head = spare_record_head->next;
    if (spare_record_head != 0)
        spare_record_head->previous = 0;
    --spare_record_count;
    goto initialize;
allocate:
    allocated_record = (qmajik_effect_record far *)
             allocate_from_pool(sizeof(qmajik_effect_record));
    if (allocated_record == 0)
        report_cell_group_failure(common_allocation_message);
    else
        ++common_allocated_count;
initialize:
    record = allocated_record;
    record->next = 0;
    record->previous = 0;
    record->kind = 0;
    record->handler = 0;
    record->flags = 0;
    record->tag = 0;
    record->strength = 0;
    record->magnitude = 0;
    return allocated_record;
}
/* ===== End inlined source: nalloc.c ===== */
/* ===== Begin inlined source: bigalloc.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* Paired creature/stats record allocator recovered from MAJIK.EXE. */

/*
 * The 28-byte creature stats block hung at creature+0x14
 * (recomp/NAMING.md).  Every byte is cleared on allocation.
 */
char large_record_allocation_message[] = "get_mon1";
char detail_allocation_message[] = "get_mon2";

/* Hand out a cleared creature record with its stats block attached: pop
   the spare-creature list (0x5_1580, catalog 2), running the
   unreferenced-creature sweep when it is empty, and only then allocate
   the record/stats pair from the pool heap ("get_mon1"/"get_mon2" on
   exhaustion).  A reused record keeps its old stats pointer, kind index
   and shield byte. */
qmajik_actor far *allocate_creature_record(void)
{
    qmajik_actor far *allocated_creature;
    qmajik_actor_stats far *detail;
    qmajik_actor far *record;

    if (spare_creature_head == 0) {
        reclaim_released_creatures();
        if (spare_creature_head == 0)
            goto allocate;
    }
    allocated_creature = spare_creature_head;
    spare_creature_head = spare_creature_head->next;
    if (spare_creature_head != 0)
        spare_creature_head->previous = 0;
    record = allocated_creature;
    --spare_creature_count;
    goto initialize;
allocate:
    allocated_creature = (qmajik_actor far *)
             allocate_from_pool(sizeof(qmajik_actor));
    if (allocated_creature == 0) {
        report_cell_group_failure(large_record_allocation_message);
        goto initialize;
    }
    detail = (qmajik_actor_stats far *)
        allocate_from_pool(sizeof(qmajik_actor_stats));
    if (detail == 0)
        report_cell_group_failure(detail_allocation_message);
    record = allocated_creature;
    record->stats = detail;
    ++large_record_allocated_count;
initialize:
    record->next = 0;
    record->previous = 0;
    QMAJIK_FAR_POINTER_WORDS(record->effects).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(record->effects).offset = 0;
    record->stored_moves = 0;
    record->variant = 0;
    record->level = 0;
    record->armour = 0;
    record->glyph = 0;
    record->row = 0;
    record->column = 0;
    QMAJIK_FAR_POINTER_WORDS(record->leader).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(record->leader).offset = 0;
    QMAJIK_FAR_POINTER_WORDS(record->quarry).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(record->quarry).offset = 0;
    QMAJIK_FAR_POINTER_WORDS(record->inventory).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(record->inventory).offset = 0;
    QMAJIK_FAR_POINTER_WORDS(record->equipment_slots).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(record->equipment_slots).offset = 0;
    record->pending_action.words[1] = 0;
    record->pending_action.words[0] = 0;
    record->state_flags = 0;
    record->temperament = 0;
    record->modes = 0;
    record->stats->working_stats[0] = 0;
    record->stats->working_stats[1] = 0;
    record->stats->working_stats[2] = 0;
    record->stats->working_stats[3] = 0;
    record->stats->working_stats[4] = 0;
    record->stats->working_stats[5] = 0;
    record->stats->base_stats[0] = 0;
    record->stats->base_stats[1] = 0;
    record->stats->base_stats[2] = 0;
    record->stats->base_stats[3] = 0;
    record->stats->base_stats[4] = 0;
    record->stats->base_stats[5] = 0;
    record->stats->to_hit = 0;
    record->stats->damage = 0;
    record->stats->maximum_hit_points = 0;
    record->stats->hit_points = 0;
    record->stats->maximum_mana = 0;
    record->stats->mana = 0;
    record->stats->experience = 0L;
    record->stats->pace = 0;
    record->stats->working_pace = 0;
    record->stats->stealth = 0;
    record->stats->armour_base = 0;
    return allocated_creature;
}
/* ===== End inlined source: bigalloc.c ===== */
/* ===== Begin inlined source: itempool.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* 24-byte item/owner record allocator recovered from MAJIK.EXE. */

/*
 * The 24-byte pool record the item family lives in ("get_item1"); the
 * same shape anchors a square's chains, which is why the lockstep shims
 * call it the owner record (catalog 2 and 9).  The Turbo C clear keeps
 * the effects far pointer as a word pair.  Every byte is cleared on
 * allocation.
 */
char item_record_allocation_message[] = "get_item1";

/* Hand out a cleared 24-byte item/owner record: pop the spare list
   (0x5_1572, catalog 2), running the unreferenced-record sweep when it
   is empty, and only then ask the pool heap for fresh bytes
   ("get_item1" on exhaustion). */
qmajik_item far *allocate_item_record(void)
{
    qmajik_item far *allocated_item;
    qmajik_item far *item_to_clear;

    if (spare_item_head == 0) {
        reclaim_released_items();
        if (spare_item_head == 0)
            goto allocate_fresh_item;
    }
    allocated_item = spare_item_head;
    spare_item_head = spare_item_head->next;
    if (spare_item_head != 0)
        spare_item_head->previous = 0;
    --spare_item_count;
    goto clear_item_fields;
allocate_fresh_item:
    allocated_item = (qmajik_item far *)
        allocate_from_pool(sizeof(qmajik_item));
    if (allocated_item == 0)
        report_cell_group_failure(item_record_allocation_message);
    else
        ++item_record_allocated_count;
clear_item_fields:
    item_to_clear = allocated_item;
    item_to_clear->next = 0;
    item_to_clear->previous = 0;
    item_to_clear->level = 0;
    item_to_clear->quality = 0;
    item_to_clear->appearance = 0;
    item_to_clear->grade = 0;
    item_to_clear->row = 0;
    item_to_clear->column = 0;
    item_to_clear->variant = 0;
    item_to_clear->flags = 0;
    item_to_clear->kind = 0;
    item_to_clear->item_class = 0;
    QMAJIK_FAR_POINTER_WORDS(item_to_clear->effects).segment = 0;
    QMAJIK_FAR_POINTER_WORDS(item_to_clear->effects).offset = 0;
    return allocated_item;
}
/* ===== End inlined source: itempool.c ===== */
/* ===== Begin inlined source: relmod.c ===== */
/* Recovered pointer-release translation unit in its original code order. */

/* ===== Begin inlined source: relalloc.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* Equipment-slot pointer-bundle allocator recovered from MAJIK.EXE. */
static char pointer_bundle_allocation_message[] = "get_equip1";
char saved_bundle_overflow_message[] = "fe1";

/* Hand out a cleared sixteen-slot equipment bundle (sixteen far
   pointers, 64 bytes): reuse the newest entry of the saved-bundle
   stack when one is parked there, otherwise take fresh pool bytes
   ("get_equip1" on exhaustion). */
void far * far *allocate_equipment_slots(void)
{
    void far * far *allocated_bundle;
    void far * far *bundle;

    if (saved_bundle_count != 0) {
        allocated_bundle = (void far * far *)saved_bundles[saved_bundle_count];
        saved_bundles[saved_bundle_count] = 0;
        --saved_bundle_count;
    } else {
        if ((allocated_bundle = (void far * far *)allocate_from_pool(
                QMAJIK_EQUIPMENT_BUNDLE_BYTES)) == 0)
            report_cell_group_failure(pointer_bundle_allocation_message);
    }
    bundle = allocated_bundle;
    bundle[0] = 0;
    bundle[1] = 0;
    bundle[2] = 0;
    bundle[3] = 0;
    bundle[4] = 0;
    bundle[5] = 0;
    bundle[6] = 0;
    bundle[7] = 0;
    bundle[8] = 0;
    bundle[9] = 0;
    bundle[10] = 0;
    bundle[11] = 0;
    bundle[12] = 0;
    bundle[13] = 0;
    bundle[14] = 0;
    bundle[15] = 0;
    return allocated_bundle;
}
/* ===== End inlined source: relalloc.c ===== */
/* ===== Begin inlined source: lrelease.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* Creature-record release path recovered from MAJIK.EXE. */

/*
 * Creature-record view of the release (recomp/NAMING.md).  The record
 * goes onto the released-creature list at 0x5_1584 with state byte
 * 0x80 ("no longer there"); the reclaim sweep later moves it to the
 * spare-creature list once no holder still points at it (catalog 2).
 */
/* Release a creature record that is still live: recycle its effect
   chain, hand its item chain and slot bundle back to their pools,
   clear the owner and quarry references, mark it no-longer-there
   (0x80) and push it onto the released-creature list.  The stats
   block stays attached for reuse. */
int release_creature_record(qmajik_actor far *record)
{
    qmajik_actor far *next;

    if (record != 0 && (record->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        next = record->next;
        release_item_chain(record->inventory);
        record->inventory = 0;
        release_pointer_bundle(record->equipment_slots);
        record->equipment_slots = 0;
        free_record_chain((qmajik_effect_record far *)record->effects);
        record->effects = 0;
        record->quarry = 0;
        record->leader = 0;
        record->state_flags = QMAJIK_CREATURE_GONE;
        record->next = released_creature_head;
        if (released_creature_head != 0)
            released_creature_head->previous = record;
        released_creature_head = record;
        record->previous = 0;
        ++released_creature_count;
        record = next;
    }
    return 0;
}
/* ===== End inlined source: lrelease.c ===== */
/* ===== Begin inlined source: relfree.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* Slot-bundle and item-chain release recovered from MAJIK.EXE. */

extern char saved_bundle_overflow_message[];
/* Release a sixteen-slot equipment bundle: hand every equipped item
   chain back to the pool, then park the bundle on the saved-bundle
   stack for reuse ("fe1" when all 99 stack slots are taken). */
int release_pointer_bundle(void far * far *bundle)
{
    register int index;
    void far * far *cursor;

    if (bundle != 0) {
        cursor = bundle;
        for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
            release_item_chain(*cursor);
            ++cursor;
        }
        if (saved_bundle_count < QMAJIK_SAVED_BUNDLE_LAST_INDEX) {
            ++saved_bundle_count;
            saved_bundles[saved_bundle_count] = bundle;
        } else {
            report_cell_group_failure(saved_bundle_overflow_message);
        }
    }
    return 0;
}

/*
 * 24-byte item/owner record view of the release: the flags word at
 * +0x10 doubles as the released mark, and the effect chain at +0x14
 * is recycled as the record goes (catalog 2's owner-release).
 */
/* Release a chain of 24-byte item/owner records: recycle each one's
   effect chain, mark it released (flags word 0x80) and push it onto
   the released-owner list at 0x5_157C (catalog 2).  A chain whose
   head is already marked is left alone. */
int release_item_chain(qmajik_item far *node)
{
    qmajik_item far *next;

    QMAJIK_RETURN_IF_NULL_POOL_RECORD(node);
    if (node->flags == QMAJIK_RECORD_FREED)
        return 0;
    while (node != 0) {
        next = node->next;
        free_record_chain((qmajik_effect_record far *)node->effects);
        node->effects = 0;
        node->flags = QMAJIK_RECORD_FREED;
        node->next = released_item_head;
        if (released_item_head != 0)
            released_item_head->previous = node;
        released_item_head = node;
        node->previous = 0;
        ++released_item_count;
        node = next;
    }
    return 0;
}
/* ===== End inlined source: relfree.c ===== */
/* ===== End inlined source: relmod.c ===== */
/* ===== Begin inlined source: linkrecy.c ===== */
#include "qapi.h"
#include "poolmem.h"
/* Plain pool-record recycling recovered from MAJIK.EXE. */

/*
 * Generic pool-record view: only the links and the header flags word
 * matter to the recycler.  Flags 0x80 marks a record already on the
 * free list (catalog 2's simple release).
 */
/* Free a chain of plain pool records: mark each one freed (flags word
   0x80) and push it onto the free list at 0x5_1578 (catalog 2).  A
   chain whose head is already marked is left alone. */
int free_record_chain(qmajik_effect_record far *node)
{
    qmajik_effect_record far *next;

    if (node->flags == QMAJIK_RECORD_FREED)
        return 0;

    while (node != 0) {
        next = node->next;
        node->flags = QMAJIK_RECORD_FREED;
        node->next = freed_record_head;
        if (freed_record_head != 0)
            freed_record_head->previous = node;
        freed_record_head = node;
        node->previous = 0;
        ++freed_record_count;
        node = next;
    }
    return 0;
}
/* ===== End inlined source: linkrecy.c ===== */

/* Reclaim sweeps operate directly on the semantically named shared lists. */
/* ===== Begin inlined source: sweeps.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "poolmem.h"
/* Unreferenced released-record reclamation recovered from MAJIK.EXE. */

/*
 * The three sweeps below are the same code with five numbers changed
 * (catalog 2): each walks one of the released-record lists, checks the
 * holder (event-queue) list for a record that still points at the
 * candidate, and moves unreferenced candidates onto the matching spare
 * list, ready for reallocation.  Only the links of the candidate are
 * touched.
 */
/* Holder-record views: an event-queue record keeps a far pointer to
   what it holds after the shared header — a plain record at +0x0e, a
   24-byte item/owner record at +0x12, a creature record at +0x16. */
typedef qmajik_holder_record holder_of_record;
typedef qmajik_holder_record holder_of_item;
typedef qmajik_holder_record holder_of_creature;

/* The event-queue / holder list head at DGROUP+0x131 (flat 0x4_06A1),
   typed per sweep for the held-record slot it inspects. */
#define record_holders \
    (*(holder_of_record far * far *)(QMAJIK_GAME_DATA_BASE + \
                                            QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
#define item_holders \
    (*(holder_of_item far * far *)(QMAJIK_GAME_DATA_BASE + \
                                          QMAJIK_EVENT_QUEUE_HEAD_OFFSET))
#define creature_holders \
    (*(holder_of_creature far * far *)(QMAJIK_GAME_DATA_BASE + \
                                              QMAJIK_EVENT_QUEUE_HEAD_OFFSET))

/* Reclaim released creature records (0x5_1584): move each one no
   holder still points at (+0x16) onto the spare-creature list at
   0x5_1580. */
int reclaim_released_creatures(void)
{
    register int referenced;
    qmajik_actor far *node;
    qmajik_actor far *next;
    holder_of_creature far *holder;

    node = released_creature_head;
    while (node != 0) {
        next = node->next;
        holder = creature_holders;
        referenced = 0;
        while (holder != 0) {
            if (holder->held_creature == node) {
                referenced = 1;
                break;
            }
            holder = holder->next;
        }
        if (!referenced) {
            if (node == released_creature_head) {
                released_creature_head = node->next;
                if (released_creature_head != 0)
                    released_creature_head->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --released_creature_count;
            node->next = spare_creature_head;
            if (spare_creature_head != 0)
                spare_creature_head->previous = node;
            spare_creature_head = node;
            ++spare_creature_count;
        }
        node = next;
    }
    return 0;
}

/* Reclaim released item/owner records (0x5_157C): move each one no
   holder still points at (+0x12) onto the spare-owner list at
   0x5_1572. */
int reclaim_released_items(void)
{
    register int referenced;
    qmajik_item far *node;
    qmajik_item far *next;
    holder_of_item far *holder;

    node = released_item_head;
    while (node != 0) {
        next = node->next;
        holder = item_holders;
        referenced = 0;
        while (holder != 0) {
            if (holder->held_item == node) {
                referenced = 1;
                break;
            }
            holder = holder->next;
        }
        if (!referenced) {
            if (node == released_item_head) {
                released_item_head = node->next;
                if (released_item_head != 0)
                    released_item_head->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --released_item_count;
            node->next = spare_item_head;
            if (spare_item_head != 0)
                spare_item_head->previous = node;
            spare_item_head = node;
            ++spare_item_count;
        }
        node = next;
    }
    return 0;
}

/* Reclaim freed plain records (the free list at 0x5_1578): move each
   one no holder still points at (+0x0e) onto the spare-record list at
   0x5_156E. */
int reclaim_freed_records(void)
{
    register int referenced;
    qmajik_effect_record far *node;
    qmajik_effect_record far *next;
    holder_of_record far *holder;

    node = freed_record_head;
    while (node != 0) {
        next = node->next;
        holder = record_holders;
        referenced = 0;
        while (holder != 0) {
            if (holder->held_record == node) {
                referenced = 1;
                break;
            }
            holder = holder->next;
        }
        if (!referenced) {
            if (node == freed_record_head) {
                freed_record_head = node->next;
                if (freed_record_head != 0)
                    freed_record_head->previous = 0;
            } else {
                if (next != 0)
                    next->previous = node->previous;
                node->previous->next = next;
            }
            --freed_record_count;
            node->next = spare_record_head;
            if (spare_record_head != 0)
                spare_record_head->previous = node;
            spare_record_head = node;
            ++spare_record_count;
        }
        node = next;
    }
    return 0;
}

struct reference_source_slot {
    qmajik_actor far *source;
};

extern unsigned char parley_party_slots;
#define reference_source_table \
    ((struct reference_source_slot far *)&parley_party_slots)

/* Rebuild the holder list from the source-slot table: collect a fresh
   reference list from every non-null source, unlink and discard the
   old holder links, install the collected list as the new holder
   list, then run all three reclaim sweeps against it. */
int rebuild_related_references(void)
{
    register int index;
    qmajik_actor far *source;
    holder_of_record far *cursor;
    holder_of_record far *next;
    holder_of_record far *collected;

    index = 0;
    collected = 0;
    goto source_condition;
source_body:
    gather_square_records(&record_holders, &collected, source);
source_condition:
    source = reference_source_table[index].source;
    ++index;
    if (source != 0)
        goto source_body;

    cursor = record_holders;
    while (cursor != 0) {
        next = cursor->next;
        recycle_event(&record_holders, cursor);
        cursor = next;
    }
    record_holders = collected;

    reclaim_released_creatures();
    reclaim_released_items();
    reclaim_freed_records();
    return 0;
}
/* ===== End inlined source: sweeps.c ===== */

/* ===== Begin inlined source: keylist.c ===== */
#include "qapi.h"
#include "records.h"
/* Held-record keyed list removals recovered from MAJIK.EXE. */

/*
 * Holder-record view (see sweeps.c): after the shared header a holder
 * keeps a far pointer to what it holds — an item/owner record at
 * +0x12, a creature record at +0x16.
 */
typedef qmajik_holder_record keyed_link;

/* Take from the list the first holder whose held-creature pointer
   (+0x16) matches, unlinked but not freed; null when none does. */
keyed_link far *take_holder_of_creature(
    keyed_link far * far *head, void far *key)
{
    keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->held_creature == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}

/* Take from the list the first holder whose held-item pointer (+0x12)
   matches, unlinked but not freed; null when none does. */
keyed_link far *take_holder_of_item(
    keyed_link far * far *head, void far *key)
{
    keyed_link far *node;

    node = *head;
    while (node != 0) {
        if (node->held_item == key) {
            unlink_node_from_tail_order(head, node);
            return node;
        }
        node = node->next;
    }
    return 0;
}
/* ===== End inlined source: keylist.c ===== */

/* ===== Begin inlined source: heldrm.c ===== */
#include "qapi.h"
#include "records.h"
/* Remove the holder associated with a particular held record. */

/*
 * Holder-record view (see sweeps.c): only the forward link and the
 * held plain-record pointer at +0x0e matter to this walk.
 */
typedef qmajik_holder_record held_record_holder;

/* Take from the list the first holder whose held-record pointer
   (+0x0e) matches, unlinked but not freed; null when none does. */
held_record_holder far *take_holder_of_record(
    held_record_holder far * far *head, void far *held_record)
{
    held_record_holder far *cursor;

    cursor = *head;
    while (cursor != 0) {
        if (cursor->held_record == held_record) {
            unlink_node_from_tail_order(head, cursor);
            return cursor;
        }
        cursor = cursor->next;
    }
    return 0;
}
/* ===== End inlined source: heldrm.c ===== */

/* ===== Begin inlined source: linktail.c ===== */
#include "qapi.h"
#include "records.h"
/* Doubly-linked list unlink recovered from MAJIK.EXE. */

/* Unlink a record from a doubly-linked list, fixing the head when the
   record led it, and clear both of the record's links. */
int unlink_node_from_tail_order(qmajik_link_node far * far *head,
                                qmajik_link_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    if (*head == record)
        *head = record->next;
    record->next = 0;
    record->previous = 0;
    return 0;
}
/* ===== End inlined source: linktail.c ===== */
/* ===== Begin inlined source: stalehld.c ===== */
#include "qapi.h"
#include "actors.h"
/* Remove holders whose referenced records have been released. */

/* Walk a holder list and unlink every holder whose held creature is
   gone (state 0x80) or whose held item or plain record has been
   released back to its pool (flags word 0x80). */
int remove_stale_holders(qmajik_holder_record far * far *head)
{
    qmajik_holder_record far *current;
    qmajik_holder_record far *next;
    register int remove;

    current = *head;
    while (current != 0) {
        next = current->next;
        remove = 0;
        if (current->held_creature != 0 &&
            (((qmajik_actor far *)current->held_creature)->state_flags &
             QMAJIK_CREATURE_GONE) != 0)
            remove = 1;
        if (current->held_item != 0 &&
            ((qmajik_item far *)current->held_item)->flags == QMAJIK_RECORD_FREED)
            remove = 1;
        if (current->held_record != 0 &&
            ((qmajik_effect_record far *)current->held_record)->flags ==
                QMAJIK_RECORD_FREED)
            remove = 1;
        if (remove)
            recycle_event(head, current);
        current = next;
    }
    return 0;
}
/* ===== End inlined source: stalehld.c ===== */
/* ===== Begin inlined source: melee.c ===== */
#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "poolmem.h"
/* Melee-hit damage, weapon wear, armour, and defender reactions,
   recovered from MAJIK.EXE. */

enum melee_rule {
    MELEE_STRENGTH_DAMAGE_THRESHOLD = 18,
    MELEE_STRENGTH_DAMAGE_DIVISOR = 2,
    MELEE_NONHERO_ARMOUR_MULTIPLIER = 3,
    MELEE_MAXIMUM_ARMOUR_PERCENT = 90,
    MELEE_PERCENT_SCALE = 100,
    MELEE_WEAPON_DAMAGE_ROLLED = 1,
    MELEE_HEALTH_MESSAGE_MINIMUM_TIER = 2,
    MELEE_PAIN_ROLL = 20,
    MELEE_PAIN_LIMIT = 3
};

typedef int melee_damage_points;
typedef int melee_armour_percent;

typedef qmajik_effect_record melee_effect;

/* 33-byte item variant descriptor (catalog 7). */
/* Eleven-byte kind entry from a class table (catalog 7). */
/* Game-state block view; only the hero pointer at +0x143 is read. */

extern unsigned char item_definition_data;
/* The per-class kind tables at 0x4_4C67 (catalog 7). */
#define melee_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
typedef int (far *melee_handler)(
    qmajik_actor far *actor, melee_effect far *record);
extern unsigned char master_variant_table_end;
/* The handler table at 0x4_E121, indexed by a record's +0x0a word. */
#define melee_handlers \
    ((melee_handler far *)(QMAJIK_MASTER_VARIANT_TAIL + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))
extern char far shared_message_buffer[];
#define melee_hands(actor) \
    ((qmajik_equipped_hands far *)(actor)->equipment_slots)
#define melee_effects(actor) \
    ((melee_effect far *)(actor)->effects)

char health_mortally_injured_message[] = " mortally injured!";
char health_slightly_hurt_message[] = " slightly hurt!";
char health_badly_damaged_message[] = " badly damaged!";
char health_wounded_message[] = " wounded!";
char health_seriously_wounded_message[] = " seriously wounded!";
char health_severely_injured_message[] = " severely injured!";
char corrosion_message[] = "the poison corrodes the weapon";
char crumble_message[] = "the weapon crumbles!";
char damage_message_format[] = "you do %d hit points of damage.";
char health_the_message[] = "the ";
char health_monster_message[] = "monster";
char health_is_message[] = " is";
char health_you_are_message[] = "you are";
char pain_message[] = "it screams out in pain!";
char melee_interrupted_message[] = "the spellcast is interrupted!";
char wakes_message[] = "it wakes up!";


/* Resolve a landed melee hit.  Damage builds from the strength total
   (the amount over 18, halved) and the damage total, plus each wielding
   hand's weapon dice; a poison effect on a weapon
   corrodes it a point per hit until it crumbles.  Only a hero of the
   listed classes with strength past 18 swings the off-hand weapon too.
   The defender's armour totals (grip resistance tripled off-hero, then armour,
   each capped at 90%) shave the damage before it lands; the hit then
   drives the health-tier message, pain squeal, possible death, waking
   or spell interruption, and finally puts the defender in hunting mode
   (hunting). */
int melee_apply_hit_damage(qmajik_actor far *attacker,
                           qmajik_actor far *defender)
{
    qmajik_item_variant far *descriptor;
    qmajik_item_variant far *descriptors;
    qmajik_item far *item = 0;
    melee_effect far *run_record;
    melee_effect far *on_damage;
    int remaining_health;
    int health_tier;
    int strength;
    int variant;
    int weapon_rolled;
    register melee_damage_points damage = 0;
    register melee_armour_percent armour;

    strength = total_actor_effect(
        attacker, QMAJIK_TAG_STRENGTH,
        attacker->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]);
    damage += (strength - MELEE_STRENGTH_DAMAGE_THRESHOLD) /
              MELEE_STRENGTH_DAMAGE_DIVISOR;
    damage = damage < 0 ? 0 : damage;
    damage += total_actor_effect(
        attacker, QMAJIK_TAG_DAMAGE_BONUS, attacker->stats->damage);

    armour = total_actor_effect(defender,
                                QMAJIK_EFFECT_GRIP_RESISTANCE, 0);
    if (defender != shared_game_state.hero)
        armour *= MELEE_NONHERO_ARMOUR_MULTIPLIER;
    armour = armour > MELEE_MAXIMUM_ARMOUR_PERCENT
                 ? MELEE_MAXIMUM_ARMOUR_PERCENT
                 : armour;

    if (melee_hands(attacker) == 0)
        goto apply_damage;
    weapon_rolled = 0;
    if (melee_hands(attacker)->right_hand == 0)
        goto offhand_gate;

    item = melee_hands(attacker)->right_hand;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_POISON) != 0) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (attacker == shared_game_state.hero)
            write_message_line(corrosion_message);
        --item->quality;
        if (item->quality <= 0) {
            if (melee_hands(attacker)->right_hand ==
                melee_hands(attacker)->left_hand)
                melee_hands(attacker)->left_hand = 0;
            melee_hands(attacker)->right_hand = 0;
            if (attacker == shared_game_state.hero)
                write_message_line(crumble_message);
            item->row = 0;
            item->column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_class_tables[item->item_class][item->kind].variants;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0) {
        damage += roll_dice_total(descriptor->secondary_dice_base,
                                  descriptor->secondary_dice_count,
                                  descriptor->secondary_dice_faces);
        weapon_rolled = MELEE_WEAPON_DAMAGE_ROLLED;
    }
    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

offhand_gate:
    variant = attacker->variant;
    if (weapon_rolled != 0) {
        if (attacker->kind_index != QMAJIK_HERO_KIND)
            goto apply_damage;
        if (strength <= MELEE_STRENGTH_DAMAGE_THRESHOLD)
            goto apply_damage;
        if (variant != QMAJIK_CLASS_ROW_01 &&
            variant != QMAJIK_CLASS_ROW_21 &&
            variant != QMAJIK_CLASS_ROW_04 &&
            variant != QMAJIK_CLASS_ROW_05 &&
            variant != QMAJIK_CLASS_ROW_03 &&
            variant != QMAJIK_CLASS_ROW_13 &&
            variant != QMAJIK_CLASS_ROW_15 &&
            variant != QMAJIK_CLASS_ROW_06)
            goto apply_damage;
    }
    if (melee_hands(attacker)->left_hand == 0)
        goto apply_damage;
    if (melee_hands(attacker)->left_hand ==
        melee_hands(attacker)->right_hand)
        goto apply_damage;

    item = melee_hands(attacker)->left_hand;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_POISON) != 0) {
        play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
        if (attacker == shared_game_state.hero)
            write_message_line(corrosion_message);
        --item->quality;
        if (item->quality <= 0) {
            melee_hands(attacker)->left_hand = 0;
            if (attacker == shared_game_state.hero)
                write_message_line(crumble_message);
            item->row = 0;
            item->column = 0;
            remove_actor_record(item, 0);
        }
    }

    descriptors = melee_class_tables[item->item_class][item->kind].variants;
    descriptor = &descriptors[item->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) == 0)
        goto apply_damage;
    if (weapon_rolled != 0) {
        if (resolve_actor_attack(attacker, defender) == 0)
            goto apply_damage;
        play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
    }
    damage += roll_dice_total(descriptor->secondary_dice_base,
                              descriptor->secondary_dice_count,
                              descriptor->secondary_dice_faces);
    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    damage = apply_material_reaction(defender, item, damage);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

apply_damage:
    /* A tag-0x405 record reacts to incoming damage through its handler. */
    on_damage = find_record_by_tag(
        melee_effects(defender), QMAJIK_TAG_TOUCH_PRIMARY);
    if (on_damage != 0)
        melee_handlers[on_damage->handler](defender, on_damage);

    damage = intercept_damage_with_shield(defender, damage);
    armour += total_actor_effect(
        defender, QMAJIK_TAG_ARMOUR_OR_POWER, defender->stats->armour_base);
    armour = armour > MELEE_MAXIMUM_ARMOUR_PERCENT
                 ? MELEE_MAXIMUM_ARMOUR_PERCENT
                 : armour;
    damage = damage - (damage * armour) / MELEE_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    defender->stats->hit_points -= damage;
    remaining_health = defender->stats->hit_points;

    if (attacker == shared_game_state.hero) {
        sprintf(shared_message_buffer,
                             damage_message_format, damage);
        write_message_line(shared_message_buffer);
    }

    if (remaining_health > 0)
        health_tier = defender->stats->maximum_hit_points / remaining_health;
    else
        health_tier = 0;

    if (health_tier == 0 ||
        health_tier >= MELEE_HEALTH_MESSAGE_MINIMUM_TIER) {
        if (defender != shared_game_state.hero) {
            strcpy(shared_message_buffer, health_the_message);
            if (find_visible_actor(
                    shared_game_state.hero->row, shared_game_state.hero->column,
                    defender->row, defender->column) != 0)
                strcat(shared_message_buffer,
                                     describe_related_owner(defender));
            else
                strcat(shared_message_buffer,
                                     health_monster_message);
            strcat(shared_message_buffer, health_is_message);
        } else {
            strcpy(shared_message_buffer,
                               health_you_are_message);
        }
        if (health_tier < QMAJIK_HEALTH_TIER_MAXIMUM_INDEX)
            strcat(shared_message_buffer,
                                 melee_health_messages[health_tier]);
        else
            strcat(shared_message_buffer,
            melee_health_messages[QMAJIK_HEALTH_TIER_MAXIMUM_INDEX]);

        if (defender == shared_game_state.hero ||
            find_visible_actor(
                shared_game_state.hero->row, shared_game_state.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(shared_message_buffer);
    }

    if (defender == shared_game_state.hero) {
        visible_actor_reaction(defender);
    } else if (defender->leader == 0 &&
               random_below(MELEE_PAIN_ROLL) < MELEE_PAIN_LIMIT) {
        write_message_line(pain_message);
        create_actor_position_record(defender);
    }

    if (defender->stats->hit_points < 0)
        destroy_actor(defender);
    if ((defender->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    /* Being hit stops the defender's running effect. */
    if ((run_record = find_record_by_kind(
             melee_effects(defender), QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(defender, run_record);

    if (defender == shared_game_state.hero || defender->leader != 0) {
        if ((defender->state_flags & QMAJIK_CREATURE_HUNTING) != 0)
            return 1;
        if (find_visible_actor(
                shared_game_state.hero->row, shared_game_state.hero->column,
                defender->row, defender->column) != 0) {
            if ((defender->state_flags & QMAJIK_CREATURE_CASTING) != 0)
                write_message_line(melee_interrupted_message);
            else
                write_message_line(wakes_message);
        }
    } else {
        defender->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
        if ((defender->state_flags & QMAJIK_CREATURE_ASLEEP) != 0 &&
            find_visible_actor(
                shared_game_state.hero->row, shared_game_state.hero->column,
                defender->row, defender->column) != 0)
            write_message_line(wakes_message);
    }
    set_record_state(defender, QMAJIK_CREATURE_HUNTING);
    return 1;
}

#undef melee_effects
#undef melee_hands
/* ===== End inlined source: melee.c ===== */
