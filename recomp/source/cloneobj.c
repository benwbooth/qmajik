/* Linked object-record cloning recovered from MAJIK.EXE. */

struct detail_record {
    struct detail_record far *previous;
    struct detail_record far *next;
    int value_08;
    int value_0a;
    int value_0c;
    int value_0e;
    int value_10;
    int value_12;
};

struct object_record {
    struct object_record far *previous;
    struct object_record far *next;
    int value_08;
    unsigned char value_0a;
    unsigned char value_0b;
    unsigned char value_0c;
    unsigned char value_0d;
    unsigned char value_0e;
    unsigned char value_0f;
    int value_10;
    unsigned char value_12;
    unsigned char value_13;
    struct detail_record far *details;
};

extern struct object_record far *allocate_object_record(void);
extern struct detail_record far *allocate_detail_record(void);

struct object_record far *clone_object_record(struct object_record far *source)
{
    struct object_record far *copy;
    struct detail_record far *source_detail;
    struct detail_record far *copy_detail;

    copy = allocate_object_record();
    copy->previous = 0;
    copy->next = 0;
    copy->value_08 = source->value_08;
    copy->value_0a = source->value_0a;
    copy->value_0b = source->value_0b;
    copy->value_0c = source->value_0c;
    copy->value_0d = source->value_0d;
    copy->value_0e = source->value_0e;
    copy->value_0f = source->value_0f;
    copy->value_10 = source->value_10;
    copy->value_12 = source->value_12;
    copy->value_13 = source->value_13;

    source_detail = source->details;
    while (source_detail != 0) {
        copy_detail = allocate_detail_record();
        copy_detail->previous = copy->details;
        if (copy->details != 0)
            copy_detail->previous->next = copy_detail;
        copy->details = copy_detail;
        copy_detail->next = 0;
        copy_detail->value_08 = source_detail->value_08;
        copy_detail->value_0a = source_detail->value_0a;
        copy_detail->value_0c = source_detail->value_0c;
        copy_detail->value_0e = source_detail->value_0e;
        copy_detail->value_10 = source_detail->value_10;
        copy_detail->value_12 = source_detail->value_12;
        source_detail = source_detail->previous;
    }
    return copy;
}
