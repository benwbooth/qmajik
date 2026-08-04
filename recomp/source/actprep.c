/* Creature-turn entry recovered from MAJIK.EXE (MAJIK+0x55F9). */

/* Creature record, 49 bytes (recomp/NAMING.md); actsee.c renames the tag
   actprep_actor_record inside the umbrella translation unit. */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;               /* +0x08: its own effect chain */
    unsigned int flags_word;         /* +0x0c: generic record flags */
    unsigned int tag;                /* +0x0e */
    void far *quarry;                /* +0x10: null until it has noticed something */
    void far *stats;                 /* +0x14: 28-byte stats block */
    int cleared_on_reuse[2];         /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                 /* +0x1c: sixteen equipment-slot pointers */
    void far *pending_action;        /* +0x20: record run in place of a turn */
    int stored_moves;                /* +0x24: banked turn credit / next-turn tick */
    unsigned char variant;           /* +0x26 */
    unsigned char kind_index;        /* +0x27 */
    unsigned char level;             /* +0x28 */
    unsigned char armour;            /* +0x29 */
    unsigned char shield;            /* +0x2a */
    unsigned char row;               /* +0x2b */
    unsigned char column;            /* +0x2c */
    unsigned char state_flags;       /* +0x2d: bit 2 = asleep/banked */
};

#ifdef QMAJIK_ACTOR_PREP_TRANSLATION_UNIT
#define initialize_actor_state(actor) \
    update_actor_awareness((struct notice_actor far *)(actor))
#else
extern void initialize_actor_state(struct actor_record far *actor);
#endif
extern int actor_minimum_value();     /* the creature's pace/speed */
extern int object_ai_turn(struct actor_record far *actor);

/* The creature turn (MAJIK+0x55F9): a banked (asleep) creature only
   re-rolls its noticing check and banks its pace as turn credit;
   anything else notices once while it still has no quarry, then takes
   its AI turn. */
int prepare_actor_state(struct actor_record far *actor)
{
    register int result;

    if (actor->state_flags & 2) {
        initialize_actor_state(actor);
        actor->stored_moves += actor_minimum_value(actor);
        return 0;
    }

    if (actor->quarry == 0)
        initialize_actor_state(actor);
    result = object_ai_turn(actor);
    return result;
}
