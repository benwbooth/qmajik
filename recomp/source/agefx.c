#include "qapi.h"
#include "gstate.h"
/* Gripping damage and shield-scaled throw effect recovered from MAJIK.EXE. */

enum age_layout {
    AGE_DGROUP_PREFIX_BYTES = 10,
    AGE_DIRECTION_TABLE_TAIL_BYTES = 40,
    AGE_GLYPH_HELP_PREFIX_BYTES = 11
};

enum age_rule {
    AGE_NONHERO_RESISTANCE_MULTIPLIER = 3,
    AGE_MAXIMUM_RESISTANCE_PERCENT = 90,
    AGE_PERCENT_SCALE = 100,
    AGE_FORCE_DIVISOR = 4,
    AGE_LIGHT_WEIGHT_LIMIT = 20,
    AGE_MEDIUM_WEIGHT_LIMIT = 50,
    AGE_HEAVY_WEIGHT_LIMIT = 100,
    AGE_VERY_HEAVY_WEIGHT_LIMIT = 175,
    AGE_MAXIMUM_WEIGHT = 250,
    AGE_DISPLACEMENT_SCALE = 20,
    AGE_HEAVY_DISPLACEMENT_PENALTY = 20,
    AGE_VERY_HEAVY_DISPLACEMENT_PENALTY = 40,
    AGE_EXTREME_DISPLACEMENT_PENALTY = 60,
    AGE_MAP_DISTANCE_DIVISOR = 10,
    AGE_DESTINATION_ROW_SHIFT = 8
};

#define AGE_FLIGHT_RECORD_ACTIVE 0x0001

typedef int age_grip_force;
typedef int age_resistance_percent;

extern unsigned char master_variant_table_end;
extern char spellcast_interrupted[];
/* Where the current area effect was centred (master_variant_table_end+2368/2370,
   flat 0x4E431/0x4E433); victims are flung directly away from it. */
#define blast_origin_row \
    (*(int far *)(&master_variant_table_end + 2368U))
#define blast_origin_column \
    (*(int far *)(&master_variant_table_end + 2370U))
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int age_resistance(qmajik_actor far *actor, int kind);
#endif
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif
#ifndef __clang__
extern void far * prepend_effect_record();
#endif
#ifndef __clang__
extern int direction_from_delta();
#endif
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern void choose_age_displacement(unsigned int row, unsigned int column,
                                    unsigned int far *new_row,
                                    unsigned int far *new_column,
                                    int distance, int direction);
#endif
#endif
#ifndef __clang__
extern void far * make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int move_actor_along_line();
#endif

static char focus_age_damage_message[] = "you are seized tightly!";
#define initialized_age_actor_message focus_age_damage_message
static char displaced_age_actor_message[] =
    "an unseen hand throws you across the room!";
static char stationary_age_actor_message[] =
    "an unseen hand shakes you around";

/* An unseen grip seizes the victim: its force, less the victim's grip
   resistance (tripled for anything that is not the hero, capped at 90%),
   comes off the hit points and interrupts a spellcast.  A survivor may then
   be thrown away from the blast origin: the throw distance falls off in
   bands of the shield byte, and travel runs as an item-flight effect
   with a flight-destination child.  The position is captured before
   move_actor_along_line runs, so the "thrown across the room" line can
   never be chosen (as recovered).  Answers 1 only when the victim dies. */
int apply_age_displacement(qmajik_actor far *actor,
                           qmajik_pool_record far *source)
{
    unsigned int far *row_address;
    unsigned int far *column_address;
    unsigned int destination_row;
    unsigned int destination_column;
    age_grip_force quarter_force;
    qmajik_pool_record far *effect;
    void far *destination;
    int direction;
    age_resistance_percent resistance;
    register int displacement;
    register int damage;

    if (shared_game_state.hero == actor)
        write_message_line(focus_age_damage_message);

    damage = source->magnitude;
    resistance = age_resistance(actor, QMAJIK_EFFECT_GRIP_RESISTANCE);
    if (shared_game_state.hero != actor)
        resistance *= AGE_NONHERO_RESISTANCE_MULTIPLIER;
    resistance = resistance > AGE_MAXIMUM_RESISTANCE_PERCENT
                     ? AGE_MAXIMUM_RESISTANCE_PERCENT
                     : resistance;
    damage -= damage * resistance / AGE_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    actor->stats->hit_points -= damage;
    if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
        set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        write_message_line(spellcast_interrupted);
    }
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    quarter_force = source->magnitude / AGE_FORCE_DIVISOR;
    if (actor->shield < AGE_LIGHT_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE +
                       AGE_DISPLACEMENT_SCALE;
    else if (actor->shield < AGE_MEDIUM_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE;
    else if (actor->shield < AGE_HEAVY_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE -
                       AGE_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < AGE_VERY_HEAVY_WEIGHT_LIMIT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE -
                       AGE_VERY_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < AGE_MAXIMUM_WEIGHT)
        displacement = quarter_force * AGE_DISPLACEMENT_SCALE -
                       AGE_EXTREME_DISPLACEMENT_PENALTY;
    else
        displacement = 0;

    if (displacement > 0) {
        effect = prepend_effect_record(actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                       displacement, 0, 0);
        effect->flags |= AGE_FLIGHT_RECORD_ACTIVE;
        row_address = &destination_row;
        column_address = &destination_column;
        direction = direction_from_delta(actor->row - blast_origin_row,
                                  actor->column - blast_origin_column);
        choose_age_displacement(actor->row, actor->column,
                                row_address, column_address,
                                displacement / AGE_MAP_DISTANCE_DIVISOR,
                                direction);
        /* The destination record packs row and column into its magnitude. */
        destination = make_record(
            QMAJIK_EFFECT_FLIGHT_TARGET, 0,
            (destination_row << AGE_DESTINATION_ROW_SHIFT) |
                destination_column,
            0, 0);
        insert_node_after(effect, destination);
        destination_row = actor->row;
        destination_column = actor->column;
        if (shared_game_state.hero == actor) {
            if (actor->row != destination_row && actor->column != destination_column)
                write_message_line(displaced_age_actor_message);
            else
                write_message_line(stationary_age_actor_message);
        }
        move_actor_along_line(actor, effect);
    }
    return 0;
}
