/* Kind-0x80 action gate recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md).  Only the
 * flags word at +0x10 is read here; 0x80 there marks a freed record.
 */
struct actor_record {
    struct actor_record far *next;      /* +0x00: chain link */
    struct actor_record far *previous;  /* +0x04 */
    int level;                          /* +0x08: the clamped level the factory fills */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f: variant within the kind's table */
    int flags;                          /* +0x10: 0x80 = freed record */
};

/*
 * Partial pool-record view of the triggering record; only the magnitude
 * word at +0x12 is read.
 */
struct value_record {
    struct value_record far *next;      /* +0x00 */
    struct value_record far *previous;  /* +0x04 */
    unsigned int kind;                  /* +0x08: record kind word */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: carried over to the new effect */
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * attach_item_effect();
#else
extern void far * attach_item_effect();
#endif
extern int create_event_record();

/* Unless the record is already freed, attach an effect of kind 0x8014 (top
   bit set: the low fifteen bits index master-variant entry 0x14) carrying
   the trigger's magnitude, and queue an event against it.  Answers 1 only
   for a freed record. */
int apply_kind_80_action(struct actor_record far *actor,
                         struct value_record far *value)
{
    void far *effect;

    if (actor->flags == 0x80)
        return 1;
    /* attach_item_effect(holder, kind, strength, magnitude, tag, handler) */
    effect = attach_item_effect(actor, 0x8014, 0, value->magnitude, 0, 0);
    create_event_record(10, 0, 0, actor, effect, 1, 0x2c, 0);
    return 0;
}
