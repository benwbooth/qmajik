/* Stat-scaled item fling (0x406 effect) recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block: the first two of the
 * six base stats (+0x06/+0x07) drive the fling.
 */
struct effect406_status {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char first_power;          /* +0x06: first base stat -- the 0x406 total's base */
    unsigned char second_power;         /* +0x07: second base stat -- the aim roll's base */
};

/* Partial creature-record view: only the stats pointer at +0x14 is read. */
struct effect406_actor {
    struct effect406_actor far *next;   /* +0x00 */
    struct effect406_actor far *previous; /* +0x04 */
    void far *effects;                  /* +0x08 */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    struct effect406_status far *stats; /* +0x14: the stats block above */
};

/*
 * Partial item-family view of the thing being flung: grade at +0x0c
 * divides the momentum, the square it lies on is at +0x0d/+0x0e.
 */
struct effect406_source {
    struct effect406_source far *next;  /* +0x00 */
    struct effect406_source far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c: above ten it divides the momentum */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
};

/* Partial pool-record view of the flight effect raised below. */
struct effect406_record {
    struct effect406_record far *next;  /* +0x00 */
    struct effect406_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c: bit 1 set as it is attached */
};

#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int effect406_actor_value(struct effect406_actor far *actor,
                                 int kind, int power);
#endif
extern int random_below();
extern int place_map_object();
extern void far * add_actor_record();
extern void far * create_word_record();
extern int insert_node_after();
extern int projectile_fly_to_target();

/* Fling an item at a square (the move-object command's effect): momentum
   is the actor's tag-0x406 total on its first base stat, /6*100, divided
   by the item's grade when that tops ten.  Too weak, and the item merely
   drops where it lies.  A failed tag-0x41e aim roll scatters the landing
   square by up to two each way, clamped inside the 98x48 playfield.  The
   flight runs as a kind-0x0b effect with a kind-0x3f destination child. */
int create_effect406(struct effect406_actor far *actor,
                     struct effect406_source far *source,
                     register int row, register int column)
{
    struct effect406_record far *effect;
    void far *marker;
    int first_value;
    int amount;
    int divisor;
    int second_value;

    first_value = effect406_actor_value(actor, 0x406,
                                        actor->stats->first_power);
    amount = first_value / 6 * 100;
    divisor = source->grade;
    if (divisor == 0)
        divisor = 10;
    if (divisor > 10)
        amount = amount / divisor;

    if (amount <= 0) {
        place_map_object(source->row, source->column, source);
    } else {
        second_value = effect406_actor_value(actor, 0x41e,
                                             actor->stats->second_power);
        if (random_below(100) > second_value * 3 + 4) {
            row = row + 2 - random_below(3);
            row = row < 1 ? 1 : row;
            row = row > 98 ? 98 : row;
            column = column + 2 - random_below(3);
            column = column < 1 ? 1 : column;
            column = column > 48 ? 48 : column;
        }

        /* kind 0x0b: the in-flight effect; its magnitude is the momentum */
        effect = add_actor_record(source, 0xb, 0, amount, 0, 0);
        effect->flags |= 1;
        /* kind 0x3f: flight destination, row<<8|column packed in the magnitude */
        marker = create_word_record(0x3f, 0,
                                         row << 8 | column, 0, 0);
        insert_node_after(effect, marker);
        projectile_fly_to_target(source, effect);
    }
    return 0;
}
