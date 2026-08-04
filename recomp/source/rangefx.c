/* Enchantment-window ranged effect recovered from MAJIK.EXE. */

/* Partial pool-record view of the records searched and raised here. */
struct amount_record {
    struct amount_record far *next;     /* +0x00 */
    struct amount_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: set to 1 as the new effect is attached */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: the enchantment's magnitude */
};

/*
 * Partial item-family view of the target: flags word at +0x10 (0x80 =
 * freed), kind/class bytes at +0x12/+0x13, effect chain at +0x14.
 */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    int flags;                          /* +0x10: 0x80 = freed record */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    void far *effects;                  /* +0x14: the record's effect chain */
};

/* Partial pool-record view of the triggering effect; +0x12 is its force. */
struct source_effect {
    struct source_effect far *next;     /* +0x00 */
    struct source_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: carried over to the new effects */
};

#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * find_record_by_kind();
#else
extern void far * find_record_by_kind();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int effect_is_resisted(struct actor_record far *actor,
                              struct source_effect far *source);
#endif
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * attach_item_effect();
#else
extern void far * attach_item_effect();
#endif
extern int create_event_record();

/* When the target carries a kind-4 enchantment effect (the kind the item
   factory attaches) of magnitude 30..36 and the resist check does not
   answer 1 (effect_is_resisted resolves to apply_visible_impact in this
   unit), attach two effects of kind 0x8012 (top bit set: master-variant
   entry 0x12) carrying the trigger's magnitude -- the second tagged 0x3f1
   to handler 0x68 and flagged 1 -- and queue an event against it.
   Answers 1 only when either record was already freed. */
int apply_range_gated_effect(struct actor_record far *actor,
                             struct source_effect far *source)
{
    struct amount_record far *record;
    register int resisted;

    if (actor->flags == 0x80 || source->flags == 0x80)
        return 1;

    if ((record = find_record_by_kind(actor->effects, 4)) != 0 &&
        record->magnitude >= 30 && record->magnitude <= 36) {
        resisted = effect_is_resisted(actor, source);
        if (resisted != 1) {
            /* attach_item_effect(holder, kind, strength, magnitude, tag, handler);
               -32750 is 0x8012 as a signed word */
            record = attach_item_effect(actor, -32750, 0,
                                         source->magnitude, 0, 0);
            record = attach_item_effect(actor, -32750, 0,
                                         source->magnitude, 0x3f1, 0x68);
            record->flags = 1;
            create_event_record(10, 0, 0, actor, record, 1, 0x6e, 0);
        }
    }
    return 0;
}
