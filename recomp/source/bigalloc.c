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
