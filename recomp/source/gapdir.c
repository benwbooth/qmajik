/* Direction pick away from a target, recovered from MAJIK.EXE (MAJIK+0x4BE1). */

/* Creature record view; only its square matters here. */
struct gapdir_actor {
    struct gapdir_actor far *next;
    struct gapdir_actor far *previous;
    void far *effects;               /* +0x08 */
    unsigned int flags_word;         /* +0x0c */
    unsigned int tag;                /* +0x0e */
    void far *quarry;                /* +0x10 */
    void far *stats;                 /* +0x14 */
    int cleared_on_reuse[2];         /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                 /* +0x1c */
    void far *pending_action;        /* +0x20 */
    int stored_moves;                /* +0x24 */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28 */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b: the square it stands on */
    unsigned char column;            /* +0x2c */
};

#ifndef QMAJIK_DIRECTION_TRANSLATION_UNIT
int direction_columns[10];
int direction_rows[10];
extern int far direction_from_delta(int row_delta, int column_delta);
#endif
extern int far cell_accepts_object();
extern int far rand(void);

/* Picks the direction pointing from the target toward the actor (that
   is, directly away from the target). While the square one step that
   way refuses the record, rerolls up to sixteen times -- the reroll
   spins until its odd d9-doubled draw lands on five, so every retry
   yields direction 5. Answers the direction, or 0 after sixteen
   failures. */
int choose_unnamed_direction(struct gapdir_actor far *actor,
                             struct gapdir_actor far *target)
{
    int row_delta;
    int column_delta;
    int direction;
    int attempts;

    row_delta = actor->row - target->row;
    column_delta = actor->column - target->column;
    direction = direction_from_delta(row_delta, column_delta);
    attempts = 0;
    while (cell_accepts_object(actor->row + direction_rows[direction],
                               actor->column + direction_columns[direction]) == 0
           && attempts < 16) {
        while ((direction = (rand() % 9) * 2 + 1) != 5)
            ;
        ++attempts;
    }
    if (attempts < 16)
        return direction;
    return 0;
}
