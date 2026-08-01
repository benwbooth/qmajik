/* Large-record release path recovered from MAJIK.EXE. */

struct released_large_record {
    struct released_large_record far *next;
    struct released_large_record far *previous;
    void far *payload_8;
    void far *pointer_12;
    void far *pointer_16;
    void far *detail;
    void far *chain_24;
    void far *bundle_28;
    char unused_32[13];
    unsigned char flags;
};

struct released_large_record far *released_large_head;
int released_large_count;

extern void release_pooled_chain(void far *chain);
extern void release_pointer_bundle(void far *bundle);
extern void recycle_node_payload(void far *payload);

int release_large_record(struct released_large_record far *record)
{
    struct released_large_record far *next;

    if (record != 0 && (record->flags & 0x80) == 0) {
        next = record->next;
        release_pooled_chain(record->chain_24);
        record->chain_24 = 0;
        release_pointer_bundle(record->bundle_28);
        record->bundle_28 = 0;
        recycle_node_payload(record->payload_8);
        record->payload_8 = 0;
        record->pointer_16 = 0;
        record->pointer_12 = 0;
        record->flags = 0x80;
        record->next = released_large_head;
        if (released_large_head != 0)
            released_large_head->previous = record;
        released_large_head = record;
        record->previous = 0;
        ++released_large_count;
        record = next;
    }
    return 0;
}
