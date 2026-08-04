/* Paired creature/stats record allocator recovered from MAJIK.EXE. */

/*
 * The 28-byte creature stats block hung at creature+0x14
 * (recomp/NAMING.md).  Every byte is cleared on allocation.
 */
struct creature_stats {
    unsigned char stat_copy[6];         /* +0x00 working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06 the six base stats */
    unsigned char to_hit;               /* +0x0c seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10 current hit points */
    unsigned char morale;               /* +0x12 */
    unsigned char mana;                 /* +0x13 */
    long experience;                    /* +0x14 */
    unsigned char pace_now;             /* +0x18 working pace */
    unsigned char pace;                 /* +0x19 pace trait */
    unsigned char stealth;              /* +0x1a */
    unsigned char armour_base;          /* +0x1b */
};

/*
 * The 49-byte creature record (recomp/NAMING.md).  The Turbo C clear
 * keeps far pointers as word pairs; kind_index (+0x27) and shield
 * (+0x2a) are deliberately left alone so they survive record reuse.
 */
struct large_record {
    struct large_record far *next;      /* +0x00 chain link */
    struct large_record far *previous;  /* +0x04 backward link */
    int effects_offset;                 /* +0x08 effect-chain far pointer, low word */
    int effects_segment;                /* +0x0a */
    int flags;                          /* +0x0c header flags word */
    int tag;                            /* +0x0e second identifier */
    int quarry_offset;                  /* +0x10 what-it-fixed-on far pointer, low word */
    int quarry_segment;                 /* +0x12 */
    struct creature_stats far *stats;   /* +0x14 the stats block above */
    int inventory_offset;               /* +0x18 carried-item chain far pointer, low word */
    int inventory_segment;              /* +0x1a */
    int slots_offset;                   /* +0x1c equipment-slot bundle far pointer, low word */
    int slots_segment;                  /* +0x1e */
    int spare_words[2];                 /* +0x20 cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24 banked turn credit */
    unsigned char variant;              /* +0x26 variant template index */
    unsigned char kind_index;           /* +0x27 creature-kind index; never cleared */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a never cleared on reuse */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d 0x80 = no longer there */
    unsigned char glyph;                /* +0x2e display code */
    unsigned char temperament;          /* +0x2f chase-ladder rank */
    unsigned char modes;                /* +0x30 second flags byte */
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct large_record far *large_record_free_head;
int large_record_free_count;
int large_record_allocated_count;
#endif
char large_record_allocation_message[] = "get_mon1";
char detail_allocation_message[] = "get_mon2";

/* Hand out a cleared creature record with its stats block attached: pop
   the spare-creature list (0x5_1580, catalog 2), running the
   unreferenced-creature sweep when it is empty, and only then allocate
   the record/stats pair from the pool heap ("get_mon1"/"get_mon2" on
   exhaustion).  A reused record keeps its old stats pointer, kind index
   and shield byte. */
struct large_record far *allocate_large_record(void)
{
    struct large_record far *result;
    struct creature_stats far *detail;
    struct large_record far *record;

    if (large_record_free_head == 0) {
        sweep_unreferenced_ref22();
        if (large_record_free_head == 0)
            goto allocate;
    }
    result = large_record_free_head;
    large_record_free_head = large_record_free_head->next;
    if (large_record_free_head != 0)
        large_record_free_head->previous = 0;
    record = result;
    --large_record_free_count;
    goto initialize;
allocate:
    result = (struct large_record far *)
             allocate_from_pool(sizeof(struct large_record));
    if (result == 0) {
        report_cell_group_failure(large_record_allocation_message);
        goto initialize;
    }
    detail = (struct creature_stats far *)allocate_from_pool(sizeof(struct creature_stats));
    if (detail == 0)
        report_cell_group_failure(detail_allocation_message);
    record = result;
    record->stats = detail;
    ++large_record_allocated_count;
initialize:
    record->next = 0;
    record->previous = 0;
    record->effects_segment = 0;
    record->effects_offset = 0;
    record->stored_moves = 0;
    record->variant = 0;
    record->level = 0;
    record->armour = 0;
    record->glyph = 0;
    record->row = 0;
    record->column = 0;
    record->tag = 0;
    record->flags = 0;
    record->quarry_segment = 0;
    record->quarry_offset = 0;
    record->inventory_segment = 0;
    record->inventory_offset = 0;
    record->slots_segment = 0;
    record->slots_offset = 0;
    record->spare_words[1] = 0;
    record->spare_words[0] = 0;
    record->state_flags = 0;
    record->temperament = 0;
    record->modes = 0;
    record->stats->stat_copy[0] = 0;
    record->stats->stat_copy[1] = 0;
    record->stats->stat_copy[2] = 0;
    record->stats->stat_copy[3] = 0;
    record->stats->stat_copy[4] = 0;
    record->stats->stat_copy[5] = 0;
    record->stats->stat_base[0] = 0;
    record->stats->stat_base[1] = 0;
    record->stats->stat_base[2] = 0;
    record->stats->stat_base[3] = 0;
    record->stats->stat_base[4] = 0;
    record->stats->stat_base[5] = 0;
    record->stats->to_hit = 0;
    record->stats->damage = 0;
    record->stats->maximum_hit_points = 0;
    record->stats->hit_points = 0;
    record->stats->morale = 0;
    record->stats->mana = 0;
    record->stats->experience = 0L;
    record->stats->pace = 0;
    record->stats->pace_now = 0;
    record->stats->stealth = 0;
    record->stats->armour_base = 0;
    return result;
}
