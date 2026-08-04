/* 24-byte item/owner record allocator recovered from MAJIK.EXE. */

/*
 * The 24-byte pool record the item family lives in ("get_item1"); the
 * same shape anchors a square's chains, which is why the lockstep shims
 * call it the owner record (catalog 2 and 9).  The Turbo C clear keeps
 * the effects far pointer as a word pair.  Every byte is cleared on
 * allocation.
 */
struct record_24 {
    struct record_24 far *next;         /* +0x00 chain link */
    struct record_24 far *previous;     /* +0x04 backward link */
    int level;                          /* +0x08 the clamped level the factory fills */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b copied from the descriptor */
    unsigned char grade;                /* +0x0c copied from the descriptor */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f variant within the kind table */
    int flags;                          /* +0x10 item flags; 0x80 marks a released record */
    unsigned char kind;                 /* +0x12 kind within the class table */
    unsigned char object_class;         /* +0x13 which class table */
    int effects_offset;                 /* +0x14 effect-chain far pointer, low word */
    int effects_segment;                /* +0x16 */
};

#ifndef QMAJIK_C337_STATE_DEFINED
struct record_24 far *record_24_free_head;
int record_24_free_count;
int record_24_allocated_count;
#endif
char record_24_allocation_message[] = "get_item1";

/* Hand out a cleared 24-byte item/owner record: pop the spare list
   (0x5_1572, catalog 2), running the unreferenced-record sweep when it
   is empty, and only then ask the pool heap for fresh bytes
   ("get_item1" on exhaustion). */
struct record_24 far *allocate_record_24(void)
{
    struct record_24 far *result;
    struct record_24 far *record;

    if (record_24_free_head == 0) {
        sweep_unreferenced_ref18();
        if (record_24_free_head == 0)
            goto allocate;
    }
    result = record_24_free_head;
    record_24_free_head = record_24_free_head->next;
    if (record_24_free_head != 0)
        record_24_free_head->previous = 0;
    --record_24_free_count;
    goto initialize;
allocate:
    result = (struct record_24 far *)allocate_from_pool(sizeof(struct record_24));
    if (result == 0)
        report_cell_group_failure(record_24_allocation_message);
    else
        ++record_24_allocated_count;
initialize:
    record = result;
    record->next = 0;
    record->previous = 0;
    record->level = 0;
    record->quality = 0;
    record->appearance = 0;
    record->grade = 0;
    record->row = 0;
    record->column = 0;
    record->variant = 0;
    record->flags = 0;
    record->kind = 0;
    record->object_class = 0;
    record->effects_segment = 0;
    record->effects_offset = 0;
    return result;
}
