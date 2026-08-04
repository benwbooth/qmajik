#include "gstate.h"
/* Random actor-direction update recovered from MAJIK.EXE. */

/* Creature-record view (recomp/NAMING.md, catalog 3). */
struct actor_record {
    struct actor_record far *next;      /* +0x00 chain link */
    struct actor_record far *previous;  /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    void far *leader;                   /* +0x0c band leader, when following one */
    void far *quarry;                   /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 28-byte stats/kind block */
    void far *inventory;                /* +0x18 pack chain */
    void far *slots;                    /* +0x1c sixteen equipment-slot pointers */
    int spare_words[2];                 /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 turn credit banked instead of acting */
    unsigned char variant;              /* +0x26 variant template it was made from */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 level */
    unsigned char armour;               /* +0x29 armour byte */
    unsigned char shield;               /* +0x2a shield byte */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d state bits; 0x02 = asleep/banked */
};

/* Pool-record header view: the wander effect keeps its direction in
   the record's magnitude word at +0x12. */
struct action_record {
    struct action_record far *next;     /* +0x00 chain link */
    struct action_record far *previous; /* +0x04 backward link */
    unsigned int kind;                  /* +0x08 record kind word */
    unsigned int handler;               /* +0x0a handler-table index (0x4E121) */
    unsigned int flags;                 /* +0x0c flags word */
    unsigned int tag;                   /* +0x0e second identifier */
    unsigned int strength;              /* +0x10 strength word */
    int direction;                      /* +0x12 magnitude word, reused as the
                                           wander direction (1..9, never 5) */
};

#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
/* Eight-byte grid entry (catalog 9).  The kind word keeps the recovered
   name `kind`: movall.c bridges it onto the leaves.c definition with
   `#define kind state`, so both names are load-bearing. */
struct map_cell {
    unsigned int floor_list;   /* +0x00 slot in the floor-list table (0x40ACA) */
    unsigned int creature;     /* +0x02 slot in the creature-list table (0x40ACE) */
    unsigned int record_list;  /* +0x04 slot in the record-list table (0x40AD2) */
    int kind;                  /* +0x06 the square's kind word; 2 = open floor */
};

struct map_row {
    struct map_cell cells[50];
};

extern struct map_row far *map_grid;
#endif

/* Game-state block view; only the hero pointer is read. */
struct confusion_shared_state {
    char before_hero[0x143];            /* view metrics, clock, acting creature */
    struct actor_record far *hero;      /* +0x143 the hero pointer (0x406B3) */
};

#define confusion_shared \
    (*(struct confusion_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd000a;
#define direction_column_delta \
    ((int far *)(QMAJIK_GAME_DATA_BASE + 16U))
#define direction_row_delta ((int far *)&nd000a)
extern int random_below();
extern int update_actor_awareness(struct actor_record far *actor);
extern int object_attempt_step();
extern int remove_actor_effect_chain();
extern int update_actor_rest();
extern int write_message_line();
extern int object_attempt_step();
extern int update_actor_rest();

#ifndef QMAJIK_OMIT_CONFUSION_TICK
#ifndef QMAJIK_NATIVE_DATA_STAT
char confusion_message[] = "WHA' HUH?";
#endif

/* Confusion tick, two chances in twenty (d20 < 2): a leader the
   creature has not fixed on becomes its quarry instead; otherwise
   it blurts the message (when it is the hero), steps in a random
   non-5 direction, and rests. */
int object_confusion_effect_tick(struct actor_record far *actor)
{
    register int direction;

    if (random_below(20) < 2) {
        if (actor->leader != 0 &&
            actor->leader != actor->quarry) {
            actor->quarry = actor->leader;
            goto no_confused_action;
        }
        if (actor == confusion_shared.hero)
            write_message_line(confusion_message);
        while ((direction = random_below(9)) == 5)
            ;
        object_attempt_step(actor, direction);
        update_actor_rest(actor);
        return 1;
    }

no_confused_action:
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_WANDERING_UPDATE
/* Wander tick: an asleep/banked creature with no leader rolls its
   awareness and drops the wander effect once it notices something.
   Otherwise it keeps walking the direction stored in the effect's
   magnitude word, re-rolling a non-5 direction when the stored one is
   out of range, banking a move on a blocked step, and -- one time in
   five after a successful step -- looking for an open-floor (kind 2)
   neighbour to turn toward, or dropping the effect when it has a
   leader or has noticed something. */
int update_actor_wandering(struct actor_record far *actor,
                           struct action_record far *action)
{
    register int result;
    register int direction;

    if ((actor->state_flags & 2) != 0) {
        if (actor->leader == 0) {
            result = update_actor_awareness(actor);
            if (result != 0)
                remove_actor_effect_chain(actor, action);
        }
        update_actor_rest(actor);
    } else {
        if (action->direction == 0)
            goto choose_direction;
        if (action->direction < 1)
            goto choose_direction;
        if (action->direction > 9)
            goto choose_direction;
        if (action->direction != 5)
            goto direction_ready;
choose_direction:
        while ((action->direction = random_below(9)) == 5)
            ;
direction_ready:

        result = object_attempt_step(actor, action->direction);
        if (result == 0)
            ++actor->stored_moves;
        if (result != 0) {
            if (random_below(100) >= 21)
                return 1;
        }

        if (actor->leader != 0)
            goto remove_action;
        if (actor->quarry == 0)
            result = update_actor_awareness(actor);
        if (result != 0)
            goto remove_action;
        if (actor->quarry == 0)
            goto search_directions;

remove_action:
        remove_actor_effect_chain(actor, action);
        goto finished;

search_directions:
        for (result = 1; result < 10; ++result) {
            direction = random_below(9);
            if (direction == 5)
                ++direction;
            if (map_grid[(unsigned)actor->row +
                         direction_row_delta[direction]]
                    .cells[(unsigned)actor->column +
                           direction_column_delta[direction]]
                    .kind == 2) {
                action->direction = direction;
                return 1;
            }
        }
finished:
        ;
    }
    return 1;
}
#endif
