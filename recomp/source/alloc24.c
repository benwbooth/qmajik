/* Common 24-byte record allocator recovered from MAJIK.EXE. */

struct record_24 {
    struct record_24 far *next;
    struct record_24 far *previous;
    int value_8;
    unsigned char byte_10;
    unsigned char byte_11;
    unsigned char byte_12;
    unsigned char byte_13;
    unsigned char byte_14;
    unsigned char byte_15;
    int value_16;
    unsigned char byte_18;
    unsigned char byte_19;
    int value_20;
    int value_22;
};

struct record_24 far *record_24_free_head;
int record_24_free_count;
int record_24_allocated_count;
char record_24_allocation_message[] = "record allocation failed";

extern void replenish_record_24(void);
extern void far *allocate_memory(unsigned bytes);
extern void allocation_failure(char far *message);

struct record_24 far *allocate_record_24(void)
{
    struct record_24 far *result;
    struct record_24 far *record;

    if (record_24_free_head == 0) {
        replenish_record_24();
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
    result = (struct record_24 far *)allocate_memory(sizeof(struct record_24));
    if (result == 0)
        allocation_failure(record_24_allocation_message);
    else
        ++record_24_allocated_count;
initialize:
    record = result;
    record->next = 0;
    record->previous = 0;
    record->value_8 = 0;
    record->byte_10 = 0;
    record->byte_11 = 0;
    record->byte_12 = 0;
    record->byte_13 = 0;
    record->byte_14 = 0;
    record->byte_15 = 0;
    record->value_16 = 0;
    record->byte_18 = 0;
    record->byte_19 = 0;
    record->value_22 = 0;
    record->value_20 = 0;
    return result;
}
