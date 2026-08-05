#include "qapi.h"
#include "actors.h"
/* Stat-scaled item flight recovered from MAJIK.EXE. */

typedef qmajik_actor fling_actor;

/*
 * Partial item-family view of the thing being flung: grade at +0x0c
 * divides the momentum, the square it lies on is at +0x0d/+0x0e.
 */
typedef qmajik_item flung_item;

typedef qmajik_effect_record flight_effect;

#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int fling_actor_effect_total(fling_actor far *actor,
                                    int kind, int base_value);
#endif
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int place_on_map();
#endif
#ifndef __clang__
extern void far * attach_item_effect();
#endif
#ifndef __clang__
extern void far * make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int projectile_fly_to_target();
#endif

/* Fling an item at a square (the move-object command's effect): momentum
   is the actor's tag-0x406 total on its first base stat, /6*100, divided
   by the item's grade when that tops ten.  Too weak, and the item merely
   drops where it lies.  A failed tag-0x41e aim roll scatters the landing
   square by up to two each way, clamped inside the 98x48 playfield.  The
   flight runs as a kind-0x0b effect with a kind-0x3f destination child. */
int start_item_flight(fling_actor far *actor,
                      flung_item far *item,
                      register int target_row,
                      register int target_column)
{
    flight_effect far *flight;
    void far *destination;
    int strength;
    int momentum;
    int grade;
    int dexterity;

    strength = fling_actor_effect_total(actor, QMAJIK_TAG_STRENGTH,
                                        actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]);
    momentum = strength / QMAJIK_FLIGHT_STRENGTH_DIVISOR *
               QMAJIK_FLIGHT_MOMENTUM_SCALE;
    grade = item->grade;
    if (grade == 0)
        grade = QMAJIK_FLIGHT_DEFAULT_GRADE;
    if (grade > QMAJIK_FLIGHT_HEAVY_GRADE_THRESHOLD)
        momentum = momentum / grade;

    if (momentum <= 0) {
        place_on_map(item->row, item->column, item);
    } else {
        dexterity = fling_actor_effect_total(actor, QMAJIK_TAG_DEXTERITY,
                                             actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
        if (random_below(QMAJIK_FLIGHT_AIM_ROLL_FACES) >
                dexterity * QMAJIK_FLIGHT_DEXTERITY_MULTIPLIER +
                QMAJIK_FLIGHT_AIM_BASE) {
            target_row = target_row + QMAJIK_FLIGHT_SCATTER_RADIUS -
                         random_below(QMAJIK_FLIGHT_SCATTER_ROLL_FACES);
            target_row =
                target_row < QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    ? QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    : target_row;
            target_row =
                target_row > QMAJIK_PLAYABLE_MAXIMUM_ROW
                    ? QMAJIK_PLAYABLE_MAXIMUM_ROW
                    : target_row;
            target_column =
                target_column + QMAJIK_FLIGHT_SCATTER_RADIUS -
                random_below(QMAJIK_FLIGHT_SCATTER_ROLL_FACES);
            target_column =
                target_column < QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    ? QMAJIK_PLAYABLE_MINIMUM_COORDINATE
                    : target_column;
            target_column =
                target_column > QMAJIK_PLAYABLE_MAXIMUM_COLUMN
                    ? QMAJIK_PLAYABLE_MAXIMUM_COLUMN
                    : target_column;
        }

        /* The flight carries momentum; its child stores the packed target. */
        flight = attach_item_effect(item, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                    momentum, 0, 0);
        flight->flags |= QMAJIK_RECORD_RUN_CONTINUES;
        destination = make_record(
            QMAJIK_EFFECT_FLIGHT_TARGET, 0,
            target_row << QMAJIK_FLIGHT_TARGET_ROW_SHIFT | target_column,
            0, 0);
        insert_node_after(flight, destination);
        projectile_fly_to_target(item, flight);
    }
    return 0;
}
