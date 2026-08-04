/* Record preparation and head insertion recovered from MAJIK.EXE. */

#ifndef QMAJIK_OMIT_RECORD_HEADS
/* A prepared pool record: the fields prepare_record fills (kind,
   strength, magnitude, tag, handler -- recomp/NAMING.md). */
struct prepared_record {
    struct prepared_record far *next;
    struct prepared_record far *previous;
    int kind;              /* +0x08: the record's primary key */
    int handler;           /* +0x0a: index into the handler table at 0x4E121 */
    unsigned int flags;    /* +0x0c */
    int tag;               /* +0x0e: the second identifier */
    int strength;          /* +0x10 */
    int magnitude;         /* +0x12 */
};

/* The record a new one is hung from: its own effect chain at +0x08, the
   contents chain at +0x14. */
struct record_holder {
    void far *next;
    void far *previous;
    struct prepared_record far *effects;    /* +0x08 */
    unsigned int flags;                     /* +0x0c */
    unsigned int tag;                       /* +0x0e */
    void far *quarry;                       /* +0x10 */
    struct prepared_record far *contents;   /* +0x14 */
};

extern struct prepared_record far *allocate_pool_record(void);
/* prepare_record: writes kind/strength/magnitude/tag/handler and clears
   both links. */
extern int prepare_record(int far *record, int kind, int strength,
                            int magnitude, int tag, int handler);

/* LINK_EFFECT (MAJIK+0x66F1): makes a record and prepends it to the
   owner's effect chain at +0x08 (a creature's own effects). */
struct prepared_record far *prepend_effect_record(struct record_holder far *owner,
                                          int kind, int strength,
                                          int magnitude, int tag,
                                          int handler)
{
    struct prepared_record far *record;

    record = allocate_pool_record();
    prepare_record((int far *)record, kind, strength, magnitude,
                     tag, handler);
    record->next = owner->effects;
    if (record->next != 0)
        record->next->previous = record;
    owner->effects = record;
    return record;
}

/* MAJIK+0x6767: the same, onto the owner's contents chain at +0x14. */
struct prepared_record far *prepend_contents_record(struct record_holder far *owner,
                                           int kind, int strength,
                                           int magnitude, int tag,
                                           int handler)
{
    struct prepared_record far *record;

    record = allocate_pool_record();
    prepare_record((int far *)record, kind, strength, magnitude,
                     tag, handler);
    record->next = owner->contents;
    if (record->next != 0)
        record->next->previous = record;
    owner->contents = record;
    return record;
}
#endif

#ifndef QMAJIK_OMIT_VALUE_NODE
/* A 24-byte owner record, filled with the same header fields. */
struct owner_node {
    struct owner_node far *next;
    struct owner_node far *previous;
    int kind;              /* +0x08 */
    int handler;           /* +0x0a */
    int flags;             /* +0x0c */
    int tag;               /* +0x0e */
    int strength;          /* +0x10 */
    int magnitude;         /* +0x12 */
};

/* The record the new owner record is hung from, by its contents chain. */
struct owner_holder {
    void far *next;
    void far *previous;
    unsigned int kind;
    unsigned int handler;
    unsigned int flags;
    unsigned int tag;
    unsigned int strength;
    unsigned int magnitude;
    struct owner_node far *contents;    /* +0x14 */
};

extern struct owner_node far *allocate_owner_record(void);

/* MAJIK+0xE18A: makes an owner record, fills its header fields (flags
   cleared), and prepends it to the owner's contents chain at +0x14. */
void prepend_owner_record(struct owner_holder far *owner, int kind,
                       int strength, int magnitude, int tag,
                       int handler)
{
    struct owner_node far *record;

    record = allocate_owner_record();
    record->kind = kind;
    record->magnitude = magnitude;
    record->tag = tag;
    record->handler = handler;
    record->strength = strength;
    record->flags = 0;
    record->next = owner->contents;
    record->previous = 0;
    if (record->next != 0)
        record->next->previous = record;
    owner->contents = record;
}
#endif
