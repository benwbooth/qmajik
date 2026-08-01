/* Paired 49-byte/28-byte record allocator recovered from MAJIK.EXE. */

struct detail_28 {
    unsigned char byte_0;
    unsigned char byte_1;
    unsigned char byte_2;
    unsigned char byte_3;
    unsigned char byte_4;
    unsigned char byte_5;
    unsigned char byte_6;
    unsigned char byte_7;
    unsigned char byte_8;
    unsigned char byte_9;
    unsigned char byte_10;
    unsigned char byte_11;
    unsigned char byte_12;
    unsigned char byte_13;
    int word_14;
    int word_16;
    unsigned char byte_18;
    unsigned char byte_19;
    long long_20;
    unsigned char byte_24;
    unsigned char byte_25;
    unsigned char byte_26;
    unsigned char byte_27;
};

struct large_record {
    struct large_record far *next;
    struct large_record far *previous;
    int word_8;
    int word_10;
    int word_12;
    int word_14;
    int word_16;
    int word_18;
    struct detail_28 far *detail;
    int word_24;
    int word_26;
    int word_28;
    int word_30;
    int word_32;
    int word_34;
    int word_36;
    unsigned char byte_38;
    unsigned char byte_39;
    unsigned char byte_40;
    unsigned char byte_41;
    unsigned char byte_42;
    unsigned char byte_43;
    unsigned char byte_44;
    unsigned char byte_45;
    unsigned char byte_46;
    unsigned char byte_47;
    unsigned char byte_48;
};

struct large_record far *large_record_free_head;
int large_record_free_count;
int large_record_allocated_count;
char large_record_allocation_message[] = "large record allocation failed";
char detail_allocation_message[] = "detail allocation failed";

extern void replenish_large_records(void);
extern void far *allocate_memory(unsigned bytes);
extern void allocation_failure(char far *message);

struct large_record far *allocate_large_record(void)
{
    struct large_record far *result;
    struct detail_28 far *detail;
    struct large_record far *record;

    if (large_record_free_head == 0) {
        replenish_large_records();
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
             allocate_memory(sizeof(struct large_record));
    if (result == 0) {
        allocation_failure(large_record_allocation_message);
        goto initialize;
    }
    detail = (struct detail_28 far *)allocate_memory(sizeof(struct detail_28));
    if (detail == 0)
        allocation_failure(detail_allocation_message);
    record = result;
    record->detail = detail;
    ++large_record_allocated_count;
initialize:
    record->next = 0;
    record->previous = 0;
    record->word_10 = 0;
    record->word_8 = 0;
    record->word_36 = 0;
    record->byte_38 = 0;
    record->byte_40 = 0;
    record->byte_41 = 0;
    record->byte_46 = 0;
    record->byte_43 = 0;
    record->byte_44 = 0;
    record->word_14 = 0;
    record->word_12 = 0;
    record->word_18 = 0;
    record->word_16 = 0;
    record->word_26 = 0;
    record->word_24 = 0;
    record->word_30 = 0;
    record->word_28 = 0;
    record->word_34 = 0;
    record->word_32 = 0;
    record->byte_45 = 0;
    record->byte_47 = 0;
    record->byte_48 = 0;
    record->detail->byte_0 = 0;
    record->detail->byte_1 = 0;
    record->detail->byte_2 = 0;
    record->detail->byte_3 = 0;
    record->detail->byte_4 = 0;
    record->detail->byte_5 = 0;
    record->detail->byte_6 = 0;
    record->detail->byte_7 = 0;
    record->detail->byte_8 = 0;
    record->detail->byte_9 = 0;
    record->detail->byte_10 = 0;
    record->detail->byte_11 = 0;
    record->detail->byte_12 = 0;
    record->detail->byte_13 = 0;
    record->detail->word_14 = 0;
    record->detail->word_16 = 0;
    record->detail->byte_18 = 0;
    record->detail->byte_19 = 0;
    record->detail->long_20 = 0L;
    record->detail->byte_25 = 0;
    record->detail->byte_24 = 0;
    record->detail->byte_26 = 0;
    record->detail->byte_27 = 0;
    return result;
}
