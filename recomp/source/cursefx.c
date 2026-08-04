/* Three-record curse-effect construction recovered from MAJIK.EXE. */

/* The triggering effect; only its magnitude word at +0x12 is read. */
struct source_record {
    struct source_record far *next;
    struct source_record far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;              /* +0x12 curse strength */
};

/* Created-record view up to the flags word the event pump reads. */
struct effect_record {
    struct effect_record far *next;
    struct effect_record far *previous;
    int kind;
    int handler;
    int flags;                  /* +0x0c set to 1 on all three records */
};

extern struct effect_record far *create_at_head_20(
    void far *owner, int kind, int zero, int amount, int type,
    int class_value);
extern void far *create_word_record();
extern int insert_node_after();

/* Build a curse on the owner: a kind-0x80 curse mark (catalog 8, tag
   0x3ec, handler 0x7d) at the head of its chain, then two negative
   trait modifiers chained after it -- tag 0x406 at -(magnitude/5)-1 and
   tag 0x410 (the stealth trait, catalog 4) at -magnitude-1, spelled
   magnitude * -5 / 5 - 1 exactly as recovered. Creator arguments run
   (owner,) kind, strength, magnitude, tag, handler. */
int create_curse_effects(void far *owner, struct source_record far *source)
{
    struct effect_record far *second;
    struct effect_record far *first;

    first = create_at_head_20(owner, 0x80, 0, source->magnitude, 0x3ec,
                              0x7d);
    first->flags = 1;
    second = (struct effect_record far *)create_word_record(
        0x80, 0, source->magnitude * -1 / 5 - 1, 0x406, 0);
    insert_node_after(first, second);
    second->flags = 1;
    first = (struct effect_record far *)create_word_record(
        0x80, 0, source->magnitude * -5 / 5 - 1, 0x410, 0);
    insert_node_after(second, first);
    return 0;
}
