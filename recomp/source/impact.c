#include "qapi.h"
#include "gstate.h"
/* Explosive impact damage and shield-scaled throw recovered from MAJIK.EXE. */

enum impact_rule {
    IMPACT_NONHERO_MITIGATION_MULTIPLIER = 3,
    IMPACT_MAXIMUM_MITIGATION_PERCENT = 90,
    IMPACT_PERCENT_SCALE = 100,
    IMPACT_BLOOD_ROLL = 50,
    IMPACT_BLOOD_ROLL_LIMIT = 26,
    IMPACT_BLOOD_MINIMUM_DAMAGE = 13,
    IMPACT_FORCE_DIVISOR = 7,
    IMPACT_LIGHT_WEIGHT_LIMIT = 20,
    IMPACT_MEDIUM_WEIGHT_LIMIT = 50,
    IMPACT_HEAVY_WEIGHT_LIMIT = 100,
    IMPACT_VERY_HEAVY_WEIGHT_LIMIT = 175,
    IMPACT_MAXIMUM_WEIGHT = 250,
    IMPACT_DISPLACEMENT_SCALE = 20,
    IMPACT_HEAVY_DISPLACEMENT_PENALTY = 20,
    IMPACT_VERY_HEAVY_DISPLACEMENT_PENALTY = 40,
    IMPACT_EXTREME_DISPLACEMENT_PENALTY = 60,
    IMPACT_DIRECTION_ROLL = 9,
    IMPACT_MAP_DISTANCE_DIVISOR = 10,
    IMPACT_DESTINATION_ROW_SHIFT = 8
};

#define IMPACT_FLIGHT_RECORD_ACTIVE 0x0001

typedef int impact_force;
typedef int impact_mitigation_percent;

/* The hero far pointer at game-state +0x143 (flat 0x406B3). */
#define impact_hero shared_game_state.hero
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int calculate_impact_mitigation(qmajik_actor far *actor,
                                       int kind);
#endif
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern char far * describe_related_owner();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern void far * destroy_actor();
#endif
#ifndef __clang__
extern void far * prepend_effect_record();
#endif
#ifndef __clang__
extern int offset_position();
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
#ifndef __clang__
extern int set_record_state();
#endif
extern char far shared_message_buffer[];
#define impact_message_buffer shared_message_buffer

extern char impact_ears_suffix[];
extern char impact_eyes_suffix[];
extern char impact_nose_suffix[];
extern char impact_mouth_suffix[];
extern char impact_orifices_suffix[];

#ifndef QMAJIK_IMPACT_TABLE_DEFINED
char far *impact_orifice_suffixes[QMAJIK_IMPACT_ORIFICE_COUNT] = {
    impact_ears_suffix,
    impact_eyes_suffix,
    impact_nose_suffix,
    impact_mouth_suffix,
    impact_orifices_suffix
};
#endif

char impact_ears_suffix[] = "ears";
char impact_eyes_suffix[] = "eyes";
char impact_nose_suffix[] = "nose";
char impact_mouth_suffix[] = "mouth";
char impact_orifices_suffix[] = "orifices";
#ifndef impact_subject_prefix
char impact_subject_prefix[] = "the ";
#endif
char impact_initial_message[] = "blood spurts from ";
char impact_player_message[] = "KA-BLAM!!";
char impact_player_suffix[] = "your ";
char impact_subject_suffix[] = "'s ";
char impact_unseen_message[] = "you are splashed with blood and gore!";
char impact_moved_message[] = "you are thrown across the room!";
char impact_stationary_message[] = "you are slammed against the ceiling!";

/* A blast ("KA-BLAM!!") strikes a creature: the force, less the victim's
   grip resistance (count_effect_amount in this unit; tripled for
   anything that is not the hero, capped at 90%), comes off the hit points
   -- big hits spurt blood from a random orifice.  A survivor may then be
   thrown in a random direction (numpad die, 5 = stay): the distance falls
   off in bands of the shield byte, and travel runs as an item-flight
   effect with a destination child.  A thrown hero has any
   spellcast dropped back to hunting mode and hears how far he went.  Answers 1
   when the victim was already gone or dies. */
int apply_actor_impact(qmajik_actor far *actor,
                       qmajik_pool_record far *source)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    impact_force scaled_force;
    qmajik_pool_record far *flight_effect;
    qmajik_pool_record far *destination;
    int direction;
    impact_mitigation_percent mitigation;
    register int displacement;
    register int damage;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    if (source->flags == QMAJIK_RECORD_FREED)
        return 1;

    damage = source->magnitude;
    mitigation = calculate_impact_mitigation(
        actor, QMAJIK_EFFECT_GRIP_RESISTANCE);
    if (actor != impact_hero)
        mitigation = mitigation * IMPACT_NONHERO_MITIGATION_MULTIPLIER;
    mitigation = mitigation > IMPACT_MAXIMUM_MITIGATION_PERCENT
                     ? IMPACT_MAXIMUM_MITIGATION_PERCENT
                     : mitigation;
    damage -= damage * mitigation / IMPACT_PERCENT_SCALE;
    damage = damage < 0 ? 0 : damage;
    actor->stats->hit_points -= damage;

    strcpy(impact_message_buffer, impact_initial_message);
    if (actor == impact_hero) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(impact_player_message);
        strcat(impact_message_buffer, impact_player_suffix);
    } else {
        strcat(impact_message_buffer, impact_subject_prefix);
        strcat(impact_message_buffer,
                           describe_related_owner(actor));
        strcat(impact_message_buffer, impact_subject_suffix);
    }

    if (random_below(IMPACT_BLOOD_ROLL) < IMPACT_BLOOD_ROLL_LIMIT &&
        damage >= IMPACT_BLOOD_MINIMUM_DAMAGE) {
        strcat(impact_message_buffer,
               impact_orifice_suffixes[
                   random_below(QMAJIK_IMPACT_ORIFICE_COUNT) - 1]);
        if (find_visible_actor(impact_hero->row,
                                     impact_hero->column,
                                     actor->row, actor->column) != 0)
            write_message_line(impact_message_buffer);
        else
            write_message_line(impact_unseen_message);
    }

    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    scaled_force = source->magnitude / IMPACT_FORCE_DIVISOR;
    if (actor->shield < IMPACT_LIGHT_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE +
                       IMPACT_DISPLACEMENT_SCALE;
    else if (actor->shield < IMPACT_MEDIUM_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE;
    else if (actor->shield < IMPACT_HEAVY_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE -
                       IMPACT_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < IMPACT_VERY_HEAVY_WEIGHT_LIMIT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE -
                       IMPACT_VERY_HEAVY_DISPLACEMENT_PENALTY;
    else if (actor->shield < IMPACT_MAXIMUM_WEIGHT)
        displacement = scaled_force * IMPACT_DISPLACEMENT_SCALE -
                       IMPACT_EXTREME_DISPLACEMENT_PENALTY;
    else
        displacement = 0;

    if (displacement <= 0)
        return 0;

    flight_effect = prepend_effect_record(actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                         displacement, 0, 0);
    flight_effect->flags |= IMPACT_FLIGHT_RECORD_ACTIVE;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    do {
        direction = random_below(IMPACT_DIRECTION_ROLL);
    } while (direction == QMAJIK_DIRECTION_CENTER);

    offset_position(actor->row, actor->column,
                              row_pointer, column_pointer,
                              displacement / IMPACT_MAP_DISTANCE_DIVISOR,
                              direction);
    /* The destination record packs row and column into its magnitude. */
    destination = make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        (destination_row << IMPACT_DESTINATION_ROW_SHIFT) |
            destination_column,
        0, 0);
    insert_node_after(flight_effect, destination);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, flight_effect);

    if (actor == impact_hero) {
        if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0)
            set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        if (actor->row != destination_row &&
            actor->column != destination_column)
            write_message_line(impact_moved_message);
        else
            write_message_line(impact_stationary_message);
    }
    return 0;
}
