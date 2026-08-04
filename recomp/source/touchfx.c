/* Touch-effect record construction recovered from MAJIK.EXE. */

/*
 * Effect-record view of the generic pool record header (NAMING.md):
 * kind +0x08, handler +0x0a, flags +0x0c, tag +0x0e, strength +0x10,
 * magnitude +0x12.
 */
struct word_record {
    struct word_record far *next;
    struct word_record far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;
};

/* Creature record view (49 bytes, catalog 3); only the square matters here. */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;          /* +0x08 the creature's effect chain */
    void far *owner;            /* +0x0c the creature it is tamed to */
    void far *quarry;           /* +0x10 what it has fixed on */
    void far *stats;            /* +0x14 twenty-eight-byte stats block */
    void far *spare_pointer_a;  /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;            /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;  /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;           /* +0x24 banked turn credit / action cost */
    unsigned char variant;      /* +0x26 variant template index */
    unsigned char kind_index;   /* +0x27 creature-kind index */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;          /* +0x2b the square it stands on */
    unsigned char column;       /* +0x2c */
};

/* The effect that carries the touch: its magnitude is read as a level. */
struct source_record {
    struct source_record far *next;
    struct source_record far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int level;                  /* +0x12 magnitude, read as the touch level */
};

extern void far *create_at_head_8();
extern void far *create_word_record();
extern int insert_node_after();
extern int create_event_record();
extern int blink_map_position(unsigned char glyph, int row, int column);

/* Attach the kind-0xa5 touch-effect chain to a creature: a lead record
   (tag 0x405, magnitude = level), companions for tags 0x40b, 0x40e,
   0x408 (the to-hit trait) and 0x409 (the damage trait, catalog 8), an
   expiry event through handler 0x8e after level*10 turns, and a '+'
   blink on the creature's square. Creator arguments run (owner,) kind,
   strength, magnitude, tag, handler. */
int create_actor_touch_effect(struct actor_record far *actor,
                              struct source_record far *source)
{
    struct word_record far *child;
    struct word_record far *primary;

    primary = (struct word_record far *)create_at_head_8(actor, 0xa5, 0, source->level,
                               0x405, 0x8e);
    primary->flags = 1;

    child = (struct word_record far *)create_word_record(
        0xa5, 0, 5, 0x40b, 0x83);
    insert_node_after(primary, child);

    create_event_record(0, actor, (void far *)0, primary,
                        source->level * 10, 0x8e, 0);

    child = (struct word_record far *)create_word_record(
        0xa5, 0, 1, 0x40e, 0);
    insert_node_after(primary, child);
    child->flags = 1;

    child = (struct word_record far *)create_word_record(
        0xa5, 0, source->level, 0x408, 0);
    insert_node_after(primary, child);
    child->flags = 1;

    child = (struct word_record far *)create_word_record(
        0xa5, 0, source->level / 3 + 1, 0x409, 0);
    insert_node_after(primary, child);

    blink_map_position(0x2b, actor->row, actor->column);
    return 0;
}
