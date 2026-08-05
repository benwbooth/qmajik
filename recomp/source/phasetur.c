#include "qapi.h"
#include "actors.h"
/* Phase turn loop recovered from MAJIK.EXE (MAJIK+0x4747). */

/* Effect record view: handler at +0x0a, run flags at +0x0c (bit 1 chains
   a run on, 0x80 = freed), tag at +0x0e. */
typedef qmajik_effect_record phase_record;

/* The record a creature runs in place of a turn; the event-kind word at
   +0x0c indexes the handler table at 0x4E121, as the event pump does. */
typedef qmajik_effect_record phase_action;

typedef int (far *phase_handler)();

#ifdef QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT
#define phase_active_actor (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(309))
#define phase_creature_list (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(319))
#define phase_hero (*(qmajik_actor far * near *)QMAJIK_GAME_DATA_ADDRESS(323))
#else
qmajik_actor far *phase_active_actor;   /* 0x406A5: the record being run */
qmajik_actor far *phase_creature_list;  /* 0x406AF: head of the live-creature list */
qmajik_actor far *phase_hero;           /* 0x406B3: the hero */
#endif
extern unsigned char master_variant_table_end;
/* The handler table at image 0x4E121 (54B5:16D1), four bytes a slot. */
#define phase_handlers \
    ((phase_handler far *)(&master_variant_table_end + \
                           QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern void draw_hit_points(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void draw_mana(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void far *find_record_by_tag();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int player_input_loop();
#endif
#ifndef __clang__
extern int creature_turn();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int pace_after_effects();     /* the creature's pace/speed */
#endif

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
    qmajik_actor far *actor;
    phase_record far *record;
    phase_record far *next;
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
                actor->stats->base_stats[QMAJIK_CONSTITUTION_BASE_STAT_INDEX] /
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
                actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX] /
                    QMAJIK_REGENERATION_STAT_DIVISOR + 1;
            actor->stats->mana =
                actor->stats->mana > actor->stats->maximum_mana
                    ? actor->stats->maximum_mana
                    : actor->stats->mana;
            if (actor == phase_hero)
                draw_mana(actor);
        }

        hero_hit_points = phase_hero->stats->hit_points;
        if ((record = (phase_record far *)find_record_by_tag(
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
                record = (phase_record far *)find_record_by_tag(
                    next, QMAJIK_TAG_PRE_ACTION_PHASE);
            } while (record != 0);
        }

        if (handler_result == 0) {
            if ((record = (phase_record far *)find_record_by_tag(
                     actor->effects, QMAJIK_TAG_ACTION_PHASE)) == 0) {
                if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
                    if (actor->pending_action.record != 0)
                        handler_result =
                            phase_handlers[(int)((phase_action far *)
                                actor->pending_action.record)->flags](actor);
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
                if (actor->pending_action.record == 0)
                    goto record_condition;
                handler_result =
                    phase_handlers[(int)((phase_action far *)
                        actor->pending_action.record)->flags](actor);
                goto record_condition;
record_loop:
                    next = record->next;
                    if (record->handler != 0 &&
                        (handler_result = phase_handlers[record->handler](
                             actor, record)) != 0)
                        goto action_complete;
                    record = (phase_record far *)find_record_by_tag(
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
