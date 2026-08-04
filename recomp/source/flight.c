#include "gstate.h"
/* Flying-status transitions recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3). */
struct actor_record {
    struct actor_record far *next;      /* +0x00: pool-record chain */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    void far *owner;                    /* +0x0c: the creature it serves, when recruited */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: the 28-byte stats block */
    void far *inventory;                /* +0x18: carried-item list */
    void far *slots;                    /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;              /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit; each transition adds one */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: bit 0x10 = flying (treads softly) */
};

/* Game-state view (catalog section 11). */
struct shared_actor_state_record {
    char game_state_head[0x135];
    struct actor_record far *acting_creature; /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next (0x4_06A9) */
    void far *screen_grid;              /* +0x13b: glyph/attribute grid pointer (0x4_06AB) */
    void far *creature_list;            /* +0x13f: live-creature chain head (0x4_06AF) */
    struct actor_record far *hero;      /* +0x143: the hero pointer (0x4_06B3) */
};

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
#else
extern struct shared_actor_state_record shared_actor_state;
#endif
extern int random_below(int upper);

static char takeoff_message[] = "it takes off flying!";
static char landing_message[] = "it lands!";

/* Set the flying mode bit (0x10) unless already up; announced when the
   hero can see the acting creature.  Costs one banked move. */
int start_flying(struct actor_record far *actor)
{
    if ((actor->modes & 0x10) != 0)
        return 0;
    actor->modes |= 0x10;
    if (find_visible_actor(shared_actor_state.hero->row,
                           shared_actor_state.hero->column,
                           shared_actor_state.acting_creature->row,
                           shared_actor_state.acting_creature->column) != 0)
        write_message_line(takeoff_message);
    ++actor->stored_moves;
    return 1;
}

/* A flyer lands 4 times in 20 per tick, announced the same way. */
int possibly_land(struct actor_record far *actor)
{
    if ((actor->modes & 0x10) == 0 || random_below(20) < 16)
        return 0;
    actor->modes &= 0xef;
    if (find_visible_actor(shared_actor_state.hero->row,
                           shared_actor_state.hero->column,
                           shared_actor_state.acting_creature->row,
                           shared_actor_state.acting_creature->column) != 0)
        write_message_line(landing_message);
    ++actor->stored_moves;
    return 1;
}

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef shared_actor_state
#endif
