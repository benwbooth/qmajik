/* Effect halving with quality spill-over recovered from MAJIK.EXE. */

/*
 * Partial item-family view of the effect's bearer: quality at +0x0a and
 * the flags word at +0x10 (0x80 = freed).
 */
struct source_record {
    struct source_record far *next;     /* +0x00 */
    struct source_record far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a: absorbs half the effect as durability */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    int flags;                          /* +0x10: 0x80 = freed record */
};

/* Partial pool-record view of the effect being halved. */
struct target_record {
    struct target_record far *next;     /* +0x00 */
    struct target_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: what gets halved */
};

extern int random_below();
extern int detach_and_free_object_run();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void handle_negative_source_value(struct source_record far *source,
                                         struct target_record far *target);
#endif

/* Halve an effect on an item-family bearer; spent (half <= 2) it is
   detached and freed.  Otherwise the bearer's quality sometimes absorbs
   the half -- the follow-up (record destruction in this unit) would then
   finish a ruined bearer, though quality's unsigned type keeps that guard
   from ever firing (as recovered).  Answers 1 when either record is gone. */
int halve_target_record(struct source_record far *source,
                        struct target_record far *target)
{
    int half;

    if (source->flags == 0x80)
        return 1;
    if (target->flags == 0x80)
        return 1;

    half = target->magnitude / 2;
    if (half <= 2) {
        detach_and_free_object_run(source, target);
        return 1;
    }

    target->magnitude = half;
    if (random_below(10) < 4)
        source->quality -= (char)half;
    if (source->quality < 0) {
        handle_negative_source_value(source, target);
        return 1;
    }
    return 0;
}
