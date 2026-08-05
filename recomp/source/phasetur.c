#include "qconst.h"
/* Phase turn loop recovered from MAJIK.EXE (MAJIK+0x4747). */

/* Creature stats/kind block, 28 bytes at creature+0x14 (recomp/NAMING.md). */
struct phase_stats {
    unsigned char stat_copy[QMAJIK_BASE_STAT_COUNT];        /* +0x00: working copies of the six base stats */
    unsigned char first_base_stats[2]; /* +0x06: base stats one and two */
    unsigned char hit_regeneration;    /* +0x08: base stat three; /6+1 hit points a proc */
    unsigned char mana_regeneration;   /* +0x09: base stat four; /6+1 mana a proc */
    unsigned char last_base_stats[2];  /* +0x0a: base stats five and six */
    unsigned char to_hit;              /* +0x0c: seventh stat */
    unsigned char damage;              /* +0x0d: eighth stat */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: the panel's hits line */
    unsigned char maximum_mana;        /* +0x12 (the shims' morale pair, low byte) */
    unsigned char mana;                /* +0x13: the panel's Mana line */
};

/* Effect record view: handler at +0x0a, run flags at +0x0c (bit 1 chains
   a run on, 0x80 = freed), tag at +0x0e. */
struct phase_record {
    struct phase_record far *next;
    struct phase_record far *previous;
    int kind;
    int handler;
    unsigned int flags;
    int tag;
};

/* The record a creature runs in place of a turn; the event-kind word at
   +0x0c indexes the handler table at 0x4E121, as the event pump does. */
struct phase_action {
    struct phase_action far *next;
    struct phase_action far *previous;
    int kind;
    int handler;
    int event_kind;
};

/* Creature record, 49 bytes (recomp/NAMING.md). The loop reads its
   effect chain, stats, pending action, turn clock, and state flags
   (bit 4 selects the pending-action path, 0x80 = gone). */
struct phase_actor {
    struct phase_actor far *next;
    struct phase_actor far *previous;
    struct phase_record far *effects;      /* +0x08 */
    unsigned int flags_word;               /* +0x0c: generic record flags */
    unsigned int tag;                      /* +0x0e */
    void far *quarry;                      /* +0x10 */
    struct phase_stats far *stats;         /* +0x14 */
    int cleared_on_reuse[QMAJIK_ALLOCATOR_CLEARED_WORDS];               /* +0x18: cleared by the pool; no reader recovered */
    void far *slots;                       /* +0x1c */
    struct phase_action far *pending_action;  /* +0x20 */
    int stored_moves;                      /* +0x24: the tick this creature acts on */
    unsigned char variant;                 /* +0x26 */
    unsigned char kind_index;              /* +0x27 */
    unsigned char level;                   /* +0x28 */
    unsigned char armour;                  /* +0x29 */
    unsigned char shield;                  /* +0x2a */
    unsigned char row;                     /* +0x2b */
    unsigned char column;                  /* +0x2c */
    unsigned char state_flags;             /* +0x2d */
};

typedef int (far *phase_handler)();

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define phase_active_actor (*(struct phase_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(309))
#define phase_creature_list (*(struct phase_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(319))
#define phase_hero (*(struct phase_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(323))
#else
struct phase_actor far *phase_active_actor;   /* 0x406A5: the record being run */
struct phase_actor far *phase_creature_list;  /* 0x406AF: head of the live-creature list */
struct phase_actor far *phase_hero;           /* 0x406B3: the hero */
#endif
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define phase_handlers \
    ((phase_handler far *)(&master_variant_table_end + \
                           QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

extern int random_below(int upper);
extern void draw_hit_points(struct phase_actor far *actor);
extern void draw_mana(struct phase_actor far *actor);
extern void far *find_record_by_tag();
extern int detach_and_free_effect();
extern int player_input_loop();
extern int creature_turn();
extern int write_message_line(char far *message);
extern int pace_after_effects();     /* the creature's pace/speed */

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define phase_monclock_message ((char near *)QMAJIK_GAME_DATA_ADDRESS(365))
#else
char phase_monclock_message[] = "monclock not incd";
#endif

/* The phase turn loop (MAJIK+0x4747): for every creature whose turn
   clock equals the argument, rolls two d10s for hit-point and mana
   regeneration (redrawing the panel when it is the hero's), runs its
   tag-0x3fe and then tag-0x414 effects through the handler table, lets
   it act -- the input pump for the hero, the creature turn otherwise,
   or its pending action when state bit 4 is set -- and, if its clock
   still has not moved, complains ("monclock not incd") and banks its
   pace in. The walk restarts from the list head after every processed
   creature, because processing can unlink records. */
int run_phase_turns(int clock)
{
    struct phase_actor far *actor;
    struct phase_record far *record;
    struct phase_record far *next;
    int player_result;
    register int handler_result;
    register int hero_hit_points;

    player_result = 0;
    actor = phase_creature_list;
    while (actor != 0) {
        if (actor->stored_moves == clock) {
            handler_result = 0;
            phase_active_actor = actor;

        if (random_below(QMAJIK_REGENERATION_ROLL_FACES) <
            QMAJIK_REGENERATION_ROLL_UNDER) {
            actor->stats->hit_points +=
                actor->stats->hit_regeneration /
                    QMAJIK_REGENERATION_STAT_DIVISOR + 1;
            actor->stats->hit_points =
                actor->stats->hit_points > actor->stats->maximum_hit_points
                    ? actor->stats->maximum_hit_points
                    : actor->stats->hit_points;
            if (actor == phase_hero)
                draw_hit_points(actor);
        }

        if (random_below(QMAJIK_REGENERATION_ROLL_FACES) <
            QMAJIK_REGENERATION_ROLL_UNDER) {
            actor->stats->mana +=
                actor->stats->mana_regeneration /
                    QMAJIK_REGENERATION_STAT_DIVISOR + 1;
            actor->stats->mana =
                actor->stats->mana > actor->stats->maximum_mana
                    ? actor->stats->maximum_mana
                    : actor->stats->mana;
            if (actor == phase_hero)
                draw_mana(actor);
        }

        hero_hit_points = phase_hero->stats->hit_points;
        if ((record = (struct phase_record far *)find_record_by_tag(
                 actor->effects, QMAJIK_TAG_PRE_ACTION_PHASE)) != 0) {
            do {
                next = record;
                while ((next->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                    next = next->next;
                next = next->next;

                if (record->handler != 0 &&
                    (handler_result = phase_handlers[record->handler](
                         actor, record)) != 0)
                    break;
                if (handler_result != 0 && record->flags != QMAJIK_RECORD_FREED)
                    detach_and_free_effect(actor, record);
                record = (struct phase_record far *)find_record_by_tag(
                    next, QMAJIK_TAG_PRE_ACTION_PHASE);
            } while (record != 0);
        }

        if (handler_result == 0) {
            if ((record = (struct phase_record far *)find_record_by_tag(
                     actor->effects, QMAJIK_TAG_ACTION_PHASE)) == 0) {
                if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
                    if (actor->pending_action != 0)
                        handler_result =
                            phase_handlers[actor->pending_action->event_kind](actor);
                    goto action_complete;
                } else {
                    if (actor != phase_hero)
                        goto run_creature_turn;
                    player_result = player_input_loop(actor);
actor_turn_complete:
                    if (phase_hero->stats->hit_points !=
                        hero_hit_points) {
                        draw_hit_points(phase_hero);
                        hero_hit_points =
                            phase_hero->stats->hit_points;
                    }
                    goto action_complete;
run_creature_turn:
                    creature_turn(actor);
                    goto actor_turn_complete;
                }
            } else {
                if ((actor->state_flags & QMAJIK_CREATURE_CASTING) == 0)
                    goto record_condition;
                if (actor->pending_action == 0)
                    goto record_condition;
                handler_result =
                    phase_handlers[actor->pending_action->event_kind](actor);
                goto record_condition;
record_loop:
                    next = record->next;
                    if (record->handler != 0 &&
                        (handler_result = phase_handlers[record->handler](
                             actor, record)) != 0)
                        goto action_complete;
                    record = (struct phase_record far *)find_record_by_tag(
                        next, QMAJIK_TAG_ACTION_PHASE);
                    if (record == 0)
                        goto action_complete;
record_condition:
                if (handler_result == 0)
                    goto record_loop;
            }

action_complete:
            if (phase_hero->stats->hit_points != hero_hit_points) {
                draw_hit_points(phase_hero);
                hero_hit_points = phase_hero->stats->hit_points;
            }
        }

            if (actor != 0 && player_result == 0 &&
                (actor->state_flags & QMAJIK_CREATURE_GONE) == 0 && actor->stored_moves == clock) {
                write_message_line(phase_monclock_message);
                actor->stored_moves += pace_after_effects(actor);
            }
            actor = phase_creature_list;
        } else {
            actor = actor->next;
        }
    }
    return 0;
}
