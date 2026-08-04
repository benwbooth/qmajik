#include "gstate.h"
/* Blindness-status message helper recovered from MAJIK.EXE. */

/* Creature record (49 bytes, catalog 3); only the modes byte matters. */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;              /* +0x08 */
    void far *owner;                /* +0x0c */
    void far *quarry;               /* +0x10 */
    void far *stats;                /* +0x14 */
    void far *spare_pointer_a;      /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                /* +0x1c */
    void far *spare_pointer_b;      /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;               /* +0x24 */
    char variant;                   /* +0x26 */
    char kind_index;                /* +0x27 */
    char level;                     /* +0x28 */
    char armour;                    /* +0x29 */
    char shield;                    /* +0x2a */
    char row;                       /* +0x2b */
    char column;                    /* +0x2c */
    char state_flags;               /* +0x2d */
    char glyph;                     /* +0x2e */
    char temperament;               /* +0x2f */
    unsigned char modes;            /* +0x30 bit 0x80 = cannot see (catalog 3) */
};

/* Game-state view (catalog 11). */
struct shared_actor_state_record {
    char game_state_head[0x143];
    struct actor_record far *hero;  /* +0x143 the hero pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)

static char player_can_see_message[] = "you can see again!";
static char actor_can_see_message[] = "the monster can see again";
static char player_not_blind_message[] = "you were not blind!";
static char actor_not_blind_message[] = "it was not blind!";

/* Clear the cannot-see bit (0x80 in the modes byte at +0x30): report
   the recovery -- or that the creature was never blind -- with wording
   picked by whether it is the hero. */
int clear_blindness_status(struct actor_record far *actor)
{
    if ((actor->modes & 0x80) != 0) {
        if (shared_actor_state.hero == actor)
            write_message_line(player_can_see_message);
        else
            write_message_line(actor_can_see_message);
        actor->modes &= 0x7f;
        return 1;
    }
    if (shared_actor_state.hero == actor)
        write_message_line(player_not_blind_message);
    else
        write_message_line(actor_not_blind_message);
    return 0;
}
