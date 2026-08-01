/* Linked-record cleanup recovered from MAJIK.EXE. */

struct cleanup_node {
    struct cleanup_node far *next;
    struct cleanup_node far *previous;
    char unused[12];
    void far *payload;
};

extern void release_payload(void far *payload);
extern void recycle_cleanup_chain(struct cleanup_node far *record);

int unlink_and_recycle_record(struct cleanup_node far *record)
{
    if (record->previous != 0)
        record->previous->next = record->next;
    if (record->next != 0)
        record->next->previous = record->previous;
    release_payload(record->payload);
    recycle_cleanup_chain(record);
    return 0;
}
