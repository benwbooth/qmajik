#include "qconst.h"
/* Choose a walkable direction away from a target (MAJIK+0x4BE1). */

/* Creature record view; only its square matters here. */
typedef struct fleeing_actor {
    struct fleeing_actor far *next;
    struct fleeing_actor far *previous;
    void far *effects;               /* +0x08 */
    unsigned int flags_word;         /* +0x0c */
    unsigned int tag;                /* +0x0e */
    void far *quarry;                /* +0x10 */
    void far *stats;                 /* +0x14 */
    int cleared_on_reuse[QMAJIK_ALLOCATOR_CLEARED_WORDS];         /* +0x18: cleared by the pool; no reader recovered */
    void far *equipment_slots;       /* +0x1c */
    void far *pending_action;        /* +0x20 */
    int stored_moves;                /* +0x24 */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28 */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b: the square it stands on */
    unsigned char column;            /* +0x2c */
} fleeing_actor;

#ifndef QMAJIK_DIRECTION_TRANSLATION_UNIT
int direction_columns[QMAJIK_DIRECTION_TABLE_ENTRIES];
int direction_rows[QMAJIK_DIRECTION_TABLE_ENTRIES];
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
int choose_direction_away(fleeing_actor far *actor,
                          fleeing_actor far *target)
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
           && attempts < QMAJIK_DIRECTION_RETRY_LIMIT) {
        while ((direction = (rand() % QMAJIK_DIRECTION_ROLL_FACES) *
                             QMAJIK_DIRECTION_ROLL_MULTIPLIER +
                             QMAJIK_DIRECTION_ROLL_BASE) !=
               QMAJIK_DIRECTION_CENTER)
            ;
        ++attempts;
    }
    if (attempts < QMAJIK_DIRECTION_RETRY_LIMIT)
        return direction;
    return 0;
}
