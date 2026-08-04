#include "gstate.h"
/* Current-actor linked-target placement recovered from MAJIK.EXE. */

/*
 * Item-record view (recomp/NAMING.md, item family): the equipment-slot
 * item being dropped.  Only the square bytes at +0x0d/+0x0e are written
 * here.
 */
struct linked_target {
    struct linked_target far *next;     /* +0x00 chain link */
    struct linked_target far *previous; /* +0x04 backward link */
    unsigned int level;                 /* +0x08 clamped item level */
    unsigned char quality;              /* +0x0a quality (0 = plain) */
    unsigned char appearance;           /* +0x0b copied from the descriptor */
    unsigned char grade;                /* +0x0c copied from the descriptor */
    unsigned char row;                  /* +0x0d the square it lies on */
    unsigned char column;               /* +0x0e */
};

/* The first three of the sixteen equipment-slot pointers hanging at
   creature+0x1c; null where the slot is empty. */
struct target_links {
    struct linked_target far *primary;   /* slot +0x00 */
    struct linked_target far *secondary; /* slot +0x04 */
    struct linked_target far *tertiary;  /* slot +0x08 */
};

/* Creature-record view (recomp/NAMING.md, catalog 3). */
struct actor_record {
    struct actor_record far *next;      /* +0x00 chain link */
    struct actor_record far *previous;  /* +0x04 backward link */
    void far *effects;                  /* +0x08 the creature's effect chain */
    void far *leader;                   /* +0x0c band leader, when following one */
    void far *quarry;                   /* +0x10 what it has fixed on */
    void far *stats;                    /* +0x14 28-byte stats/kind block */
    void far *inventory;                /* +0x18 pack chain */
    struct target_links far *targets;   /* +0x1c the sixteen equipment-slot pointers */
    int spare_words[2];                 /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 turn credit banked instead of acting */
    unsigned char variant;              /* +0x26 variant template it was made from */
    unsigned char kind_index;           /* +0x27 creature-kind index */
    unsigned char level;                /* +0x28 level */
    unsigned char armour;               /* +0x29 armour byte */
    unsigned char shield;               /* +0x2a shield byte */
    unsigned char row;                  /* +0x2b the square it stands on */
    unsigned char column;               /* +0x2c */
};

/* Game-state block at DGROUP+0 (flat 0x40570); only the hero pointer is
   read here. */
struct shared_actor_state_record {
    char before_hero[0x143];            /* view metrics, clock, queues, acting creature */
    struct actor_record far *hero;      /* +0x143 the hero pointer (0x406B3) */
};

#ifndef QMAJIK_NAV_TRANSLATION_UNIT
#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
#endif
extern int visit_chained_owner_actions();
extern int add_object_chain_to_cell();

/* Partial creature view: effect chain at +0x08, quarry at +0x10. */
struct behavior_actor {
    struct behavior_actor far *next;     /* +0x00 chain link */
    struct behavior_actor far *previous; /* +0x04 backward link */
    void far *effects;                   /* +0x08 the creature's effect chain */
    void far *leader;                    /* +0x0c band leader, when following one */
    void far *quarry;                    /* +0x10 what it has fixed on */
};

extern int move_toward_linked_actor();

#ifndef QMAJIK_OMIT_CONFUSED_WANDER
/* Turn tick for a creature carrying a kind-0x89 (scrambled-movement)
   effect: while confused it acts randomly; otherwise, once it has a
   quarry, it attaches a kind-0x1a effect (tag 0x414, handler 0xa6) and
   moves toward the quarry. */
int confused_wander_or_pursue_tick(struct behavior_actor far *actor,
                                   void far *record)
{
    if (find_record_by_key_8(actor->effects, 0x89) != 0)
        return choose_random_action(actor, record);

    if (actor->quarry != 0) {
        record = create_at_head_8(actor, 0x1a, 0, 0, 0x414, 0xa6);
        move_toward_linked_actor(actor, record);
        return 1;
    }
    return 0;
}
#endif

#ifndef QMAJIK_OMIT_LINKED_TARGET
/* When the actor is the hero, pick the first (else second/third)
   equipment-slot item whose kind-0x3eb chain check comes back clear,
   empty the slot, stamp the item with the hero's square, run its
   kind-0x3ee (leaving) action, and drop it onto the square's floor
   chain. */
int place_current_linked_target(struct actor_record far *actor)
{
    struct linked_target far *target;

    if (shared_actor_state.hero == actor) {
        target = actor->targets->primary;
        if (target != 0) {
            if (visit_chained_owner_actions(target, 0x3eb) == 0) {
                actor->targets->primary = 0;
                if (actor->targets->secondary == target)
                    actor->targets->secondary = 0;
            } else {
                target = 0;
            }
        }
        if (target == 0) {
            target = actor->targets->secondary;
            if (visit_chained_owner_actions(target, 0x3eb) != 0)
                return 0;
            if (actor->targets->secondary == actor->targets->tertiary) {
                if (visit_chained_owner_actions(target, 0x3ea) != 0)
                    return 0;
                actor->targets->tertiary = 0;
            }
            actor->targets->secondary = 0;
        }
        if (target != 0) {
            target->row = actor->row;
            target->column = actor->column;
            visit_chained_owner_actions(target, 0x3ee);
            add_object_chain_to_cell(actor->row, actor->column, target);
        }
    }
    return 0;
}
#endif
