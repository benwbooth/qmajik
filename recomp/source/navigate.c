#include "gstate.h"
/* Actor retreat-direction selection recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3): the quarry
   link and the square it stands on. */
struct actor_record {
    struct actor_record far *next;      /* +0x00: pool-record chain */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    void far *owner;                    /* +0x0c: the creature it serves, when recruited */
    struct actor_record far *quarry;    /* +0x10: what it retreats from */
    void far *stats;                    /* +0x14: the 28-byte stats block */
    void far *inventory;                /* +0x18: carried-item list */
    void far *slots;                    /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;              /* +0x20: cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
};

/* Game-state view (catalog section 11): the step tables and the hero. */
struct shared_navigation_state_record {
    char game_state_head[0x10];     /* fields before the step tables */
    int column_delta[10];           /* +0x10: per-direction column steps (0x4_0580) */
    int row_delta[10];              /* +0x24: per-direction row steps (0x4_0594) */
    char state_before_hero[0x10b];  /* +0x38: view, clocks, events, acting creature ... */
    struct actor_record far *hero;  /* +0x143: the hero pointer (0x4_06B3) */
};

#define shared_navigation_state \
    (*(struct shared_navigation_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int cell_accepts_object(int row, int column);
extern int path_reaches_coordinate(struct actor_record far *actor,
                                   int row, int column);
extern int direction_from_delta(int row_delta, int column_delta);
#ifdef QMAJIK_NAV_TRANSLATION_UNIT
extern int try_actor_direction_fallbacks();
#else
extern int try_actor_direction_fallbacks(struct actor_record far *actor,
                                         int direction);
#endif

/* Pick a retreat direction.  With a quarry that can currently see the
   actor, prefer the first adjacent passable square the quarry cannot
   reach with a straight path (a hiding step); otherwise step directly
   away from the quarry, or away from the hero when nothing has been
   fixed on.  The pick is handed to the fallback ladder, which veers
   around blocked squares. */
void choose_actor_navigation(struct actor_record far *actor)
{
    register int direction;
    register int candidate;

    if (actor->quarry != 0) {
        direction = 0;
        if (find_visible_actor(actor->quarry->row,
                               actor->quarry->column,
                               actor->row, actor->column) != 0) {
            for (candidate = 1; candidate < 10; ++candidate) {
                if (candidate != 5 &&
                    cell_accepts_object(
                        actor->row +
                            shared_navigation_state.row_delta[candidate],
                        actor->column +
                            shared_navigation_state.column_delta[candidate]) !=
                        0 &&
                    path_reaches_coordinate(
                        actor->quarry,
                        actor->row +
                            shared_navigation_state.row_delta[candidate],
                        actor->column +
                            shared_navigation_state.column_delta[candidate]) ==
                        0) {
                    direction = candidate;
                    break;
                }
            }
        }
        if (direction == 0)
            direction = direction_from_delta(
                actor->row - actor->quarry->row,
                actor->column - actor->quarry->column);
    } else {
        direction = direction_from_delta(
            actor->row - shared_navigation_state.hero->row,
            actor->column - shared_navigation_state.hero->column);
    }
    try_actor_direction_fallbacks(actor, direction);
}
