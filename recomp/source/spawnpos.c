/* Positioned temporary-record creation recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); only the square is read here. */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    void far *stats;                      /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

extern int play_sound_effect(int mode);
extern void far *create_word_record();
extern int apply_bounded_area();
extern void recycle_node_chain(void far *record);

/* Broadcast a short-lived kind-0x8092 record (top bit set: the low bits
   index the master variant table) over a radius-12 area around the
   actor's square, then free it again; plays sound-effect mode 0x10
   first.  Called for the noisy visible-actor reactions. */
int create_actor_position_record(struct actor_record far *actor)
{
    void far *record;

    play_sound_effect(0x10);
    record = create_word_record(0x8092, 0, 0x0f, 0, 0);
    apply_bounded_area(record, 0x0c, actor->row, actor->column);
    recycle_node_chain(record);
    return 0;
}
