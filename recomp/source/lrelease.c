/* Creature-record release path recovered from MAJIK.EXE. */

/*
 * Creature-record view of the release (recomp/NAMING.md).  The record
 * goes onto the released-creature list at 0x5_1584 with state byte
 * 0x80 ("no longer there"); the reclaim sweep later moves it to the
 * spare-creature list once no holder still points at it (catalog 2).
 */
struct released_large_record {
    struct released_large_record far *next;     /* +0x00 chain link */
    struct released_large_record far *previous; /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    void far *owner;                    /* +0x0c the creature it serves */
    void far *quarry;                   /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 kept for the record's next life */
    void far *inventory;                /* +0x18 carried-item chain */
    void far *slots;                    /* +0x1c sixteen-slot equipment bundle */
    char before_state_flags[13];        /* +0x20 spare words through column — untouched here */
    unsigned char state_flags;          /* +0x2d 0x80 = no longer there */
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct released_large_record far *released_creature_head;
int released_creature_count;
#endif

/* Release a creature record that is still live: recycle its effect
   chain, hand its item chain and slot bundle back to their pools,
   clear the owner and quarry references, mark it no-longer-there
   (0x80) and push it onto the released-creature list.  The stats
   block stays attached for reuse. */
int release_creature_record(struct released_large_record far *record)
{
    struct released_large_record far *next;

    if (record != 0 && (record->state_flags & 0x80) == 0) {
        next = record->next;
        release_item_chain(record->inventory);
        record->inventory = 0;
        release_pointer_bundle(record->slots);
        record->slots = 0;
        free_record_chain(record->effects);
        record->effects = 0;
        record->quarry = 0;
        record->owner = 0;
        record->state_flags = 0x80;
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
