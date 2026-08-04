/* Linked object-record cloning recovered from MAJIK.EXE. */

/* Effect record hanging from an item's +0x14 chain: the shared header
   words, all copied verbatim into the clone. */
struct detail_record {
    struct detail_record far *next;
    struct detail_record far *previous;
    int kind;                   /* +0x08: record kind */
    int handler;                /* +0x0a: handler table index */
    int flags;                  /* +0x0c */
    int tag;                    /* +0x0e: second identifier */
    int strength;               /* +0x10 */
    int magnitude;              /* +0x12 */
};

/* Item record (recomp/NAMING.md item family). */
struct object_record {
    struct object_record far *next;
    struct object_record far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    int flags;                  /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct detail_record far *effects;  /* +0x14: the item's effect chain */
};

extern struct object_record far *allocate_item_record(void);
extern struct detail_record far *allocate_pool_record(void);

/* Duplicate an item record and its whole effect chain. Every item field
   is copied; the copied effects are prepended one by one, so the clone's
   chain comes out in reverse order. The clone starts unlinked. */
void far *clone_object_record(source)
struct object_record far *source;
{
    struct object_record far *copy;
    struct detail_record far *source_detail;
    struct detail_record far *copy_detail;

    copy = allocate_item_record();
    copy->next = 0;
    copy->previous = 0;
    copy->level = source->level;
    copy->quality = source->quality;
    copy->appearance = source->appearance;
    copy->grade = source->grade;
    copy->row = source->row;
    copy->column = source->column;
    copy->variant = source->variant;
    copy->flags = source->flags;
    copy->kind = source->kind;
    copy->item_class = source->item_class;

    source_detail = source->effects;
    while (source_detail != 0) {
        copy_detail = allocate_pool_record();
        copy_detail->next = copy->effects;
        if (copy->effects != 0)
            copy_detail->next->previous = copy_detail;
        copy->effects = copy_detail;
        copy_detail->previous = 0;
        copy_detail->kind = source_detail->kind;
        copy_detail->handler = source_detail->handler;
        copy_detail->flags = source_detail->flags;
        copy_detail->tag = source_detail->tag;
        copy_detail->strength = source_detail->strength;
        copy_detail->magnitude = source_detail->magnitude;
        source_detail = source_detail->next;
    }
    return copy;
}
