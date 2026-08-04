/* Mutating linked-effect callback walk recovered from MAJIK.EXE. */

struct owner_record;

/* Effect record; the walk dispatches through its handler number. */
struct effect_record {
    struct effect_record far *next;       /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 effect kind */
    int handler;                          /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags; bit 3 = handler running, 0x80 = freed */
};

/* Record whose contents chain at +0x14 holds the effects. */
struct owner_record {
    struct owner_record far *next;        /* +0x00 chain link */
    void far *previous;                   /* +0x04 backward link */
    int level;                            /* +0x08 clamped item level */
    unsigned char quality;                /* +0x0a */
    unsigned char appearance;             /* +0x0b */
    unsigned char grade;                  /* +0x0c */
    unsigned char row;                    /* +0x0d */
    unsigned char column;                 /* +0x0e */
    unsigned char variant;                /* +0x0f */
    unsigned int flags;                   /* +0x10 item flags; bit 0 chains it to the next record */
    unsigned char kind;                   /* +0x12 kind within the class table */
    unsigned char object_class;           /* +0x13 which class table */
    struct effect_record far *effects;    /* +0x14 the item's effect chain */
};

typedef int (far *effect_handler)(struct owner_record far *owner,
                                  struct effect_record far *effect);

/* The handler table at image 0x4E121, four bytes a slot. */
extern unsigned char master_variant_table_end;
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + 1584U))

/* Run the handler of every effect of the given kind on each record of
   the owner's flagged chain.  Handlers may mutate the chain: bit 3
   guards against re-entry, and the walk resumes from the saved next
   record — or past the effect's flagged group when that record was
   freed (flags 0x80) meanwhile. */
int walk_mutating_effects(struct owner_record far *owner, int kind)
{
    struct effect_record far *effect;
    struct effect_record far *original_next;
    struct effect_record far *scan;

    while (owner != 0) {
        effect = find_record_by_tag(owner->effects, kind);
        while (effect != 0) {
            original_next = effect->next;
            scan = original_next;
            while (scan != 0 && (scan->flags & 1) != 0)
                scan = scan->next;
            if (scan != 0)
                scan = scan->next;

            if (effect->handler != 0) {
                effect->flags |= 8;
                effect_handlers[effect->handler](owner, effect);
                effect->flags &= 0xfff7;
            }

            if (original_next != 0 && original_next->flags != 0x80)
                effect = original_next;
            else
                effect = scan;
            effect = find_record_by_tag(effect, kind);
        }

        if ((owner->flags & 1) != 0)
            owner = owner->next;
        else
            owner = 0;
    }
    return 0;
}


#undef effect_handlers
