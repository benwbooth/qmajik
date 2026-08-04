#include "gstate.h"
/* Actor directed-walk update recovered from MAJIK.EXE. */

/* Creature-record view (catalog 3); the walking creature. */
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
    unsigned char state_flags;            /* +0x2d state bits */
    unsigned char glyph;                  /* +0x2e display code */
};

/* Effect-record view (catalog 1); the walk keeps its heading in the
   magnitude word. */
struct action_record {
    struct action_record far *next;       /* +0x00 chain link */
    struct action_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 record kind */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int direction;                        /* +0x12 magnitude word: the walk's heading */
};

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct shared_actor_state_record {
    char game_state_head[0x135];          /* view metrics, tables, queues — unread here */
    void far *acting_creature;            /* +0x135 creature whose turn is being taken */
    int message_line;                     /* +0x139 which message line is next */
    void far *screen_cells;               /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct actor_record far *hero;        /* +0x143 the hero pointer */
};

extern struct shared_actor_state_record shared_actor_state;
#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int kbhit(void);
extern int getch(void);
extern void remove_actor_effect_chain(struct actor_record far *actor,
                                      struct action_record far *action);
extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int object_attempt_step(struct actor_record far *actor, int direction);
extern int refresh_actor_view_edges();
extern int adjust_scrolling_view(int row, int column, int direction, int mode,
                                 unsigned char glyph);
extern int select_terrain_direction();

/* Advance a directed walk (the running command) by one step.  Escape
   aborts it (removing the walk record and banking one move); a kind-0x89
   effect on the walker randomises the heading.  After a successful step
   the hero's view edges are refreshed and the view scrolled; the corridor
   logic in select_terrain_direction then stops the walk or turns it.
   Returns 0 only when the step itself failed. */
int update_actor_directed_walk(struct actor_record far *actor,
                               struct action_record far *action)
{
    int move_result;
    int key;
    int adjustment;
    register int direction;

    if ((key = kbhit()) != 0 &&
        (key = getch()) == 27) {
        remove_actor_effect_chain(actor, action);
        ++actor->stored_moves;
        return 1;
    }

    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        while ((direction = random_below(9)) == 5)
            ;
    } else {
        direction = action->direction;
    }

    move_result = object_attempt_step(actor, direction);
    if (move_result != 0) {
        if (shared_actor_state.hero == actor)
            refresh_actor_view_edges(actor);
        adjustment = adjust_scrolling_view(actor->row, actor->column,
                                           direction, 4, actor->glyph);
        if (adjustment != 0) {
            remove_actor_effect_chain(actor, action);
            return 1;
        }
    }

    if (move_result == 0) {
        remove_actor_effect_chain(actor, action);
        adjust_scrolling_view(actor->row, actor->column,
                              direction, 4, actor->glyph);
    } else {
        if ((adjustment =
                 select_terrain_direction(actor, action->direction)) < 0)
            remove_actor_effect_chain(actor, action);
        if (adjustment > 0)
            action->direction = adjustment;
        if (move_result != 0)
            return 1;
    }
    return 0;
}
