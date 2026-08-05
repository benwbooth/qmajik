#include "qapi.h"
#include "actors.h"
/* Actor jump command. Recovered from MAJIK.EXE. */

enum jump_command_data_layout {
    JUMP_FLYING_MESSAGE_OFFSET = 2029,
    JUMP_LEVITATED_MESSAGE_OFFSET = 2059,
    JUMP_WHOOSH_MESSAGE_OFFSET = 2087,
    JUMP_TIRED_MESSAGE_OFFSET = 2097,
    JUMP_HEAVY_MESSAGE_OFFSET = 2124,
    JUMP_SHORT_MESSAGE_OFFSET = 2143,
    JUMP_FAR_MESSAGE_OFFSET = 2167
};

enum jump_command_rule {
    JUMP_CANCELLED_DIRECTION = 0,
    JUMP_RANDOM_DIRECTION_ROLL = 9,
    JUMP_SOUND_ROLL = 20,
    JUMP_SOUND_LIMIT = 11,
    JUMP_TIRING_ROLL = 20,
    JUMP_TIRING_LIMIT = 3,
    JUMP_STRENGTH_DIVISOR = 3,
    JUMP_FUMBLE_ROLL = 100,
    JUMP_DEXTERITY_SCALE = 2,
    JUMP_MINOR_FUMBLE_LIMIT = 51,
    JUMP_MAJOR_FUMBLE_PENALTY = 2,
    JUMP_LIGHT_BURDEN_LIMIT = 20,
    JUMP_MEDIUM_BURDEN_LIMIT = 50,
    JUMP_HEAVY_BURDEN_LIMIT = 100,
    JUMP_VERY_HEAVY_BURDEN_LIMIT = 175,
    JUMP_MAXIMUM_BURDEN = 250,
    JUMP_DISPLACEMENT_SCALE = 20,
    JUMP_HEAVY_DISPLACEMENT_PENALTY = 20,
    JUMP_VERY_HEAVY_DISPLACEMENT_PENALTY = 40,
    JUMP_EXTREME_DISPLACEMENT_PENALTY = 60,
    JUMP_MAP_DISTANCE_DIVISOR = 40,
    JUMP_DESTINATION_ROW_SHIFT = 8
};


typedef int jump_power;
typedef int actor_burden;

#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind(void far *records, int kind);
#endif
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int choose_actor_direction(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int play_sound_effect(qmajik_sound_effect effect);
#endif
#ifndef __clang__
extern qmajik_pool_record far *prepend_effect_record(
    qmajik_actor far *actor, int kind, int strength,
    int magnitude, int tag, int handler);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int total_actor_effect(void far *actor, int requested_tag,
                              int base_value);
#endif
#endif
#ifndef __clang__
extern int actor_weight(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int offset_position(int row, int column,
                           int far *destination_row,
                           int far *destination_column,
                           int distance, int direction);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern void far *make_record(int kind, int strength, int magnitude, int tag, int handler);
#endif
#endif
#ifndef __clang__
extern int insert_node_after(void far *position, void far *record);
#endif
#ifndef __clang__
extern int move_actor_along_line(qmajik_actor far *actor,
                                 qmajik_pool_record far *record);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges(void far *actor);
#endif
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
#ifndef __clang__
extern int pace_after_effects(void far *actor);
#endif
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define jump_flying_message \
    ((char near *)&command_message_data + JUMP_FLYING_MESSAGE_OFFSET)
#define jump_levitated_message \
    ((char near *)&command_message_data + JUMP_LEVITATED_MESSAGE_OFFSET)
#define jump_whoosh_message \
    ((char near *)&command_message_data + JUMP_WHOOSH_MESSAGE_OFFSET)
#define jump_tired_message \
    ((char near *)&command_message_data + JUMP_TIRED_MESSAGE_OFFSET)
#define jump_heavy_message \
    ((char near *)&command_message_data + JUMP_HEAVY_MESSAGE_OFFSET)
#define jump_short_message \
    ((char near *)&command_message_data + JUMP_SHORT_MESSAGE_OFFSET)
#define jump_far_message \
    ((char near *)&command_message_data + JUMP_FAR_MESSAGE_OFFSET)
#else
static char jump_flying_message[] = "you are flying and can't jump";
static char jump_levitated_message[] = "can't jump while levitated!";
static char jump_whoosh_message[] = "Whoosh!!!";
static char jump_tired_message[] = "you are tired, better wait";
static char jump_heavy_message[] = "too heavy to jump!";
static char jump_short_message[] = "you don't jump very far";
static char jump_far_message[] = "you leap some distance!";
#endif

/* The 'j' command: jump. A confused actor jumps in a random noncentral
   direction. Power is a third of the strength total, docked one or two
   when a doubled dexterity check fails;
   carried weight then bands the distance (power*20 plus 20 down to
   minus 60, in fifths of a square) and may ground the jump entirely.
   A 3-in-20 roll first strains the jumper with a one-point strength
   drain. The flight itself is a movement record grouped with a packed
   row-and-column destination record, walked by move_actor_along_line. */
int jump_actor(qmajik_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    qmajik_pool_record far *record;
    qmajik_pool_record far *secondary;
    int direction;
    actor_burden burden;
    register int displacement;
    register jump_power power;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(jump_flying_message);
    } else if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
        write_message_line(jump_levitated_message);
    } else {
        if (find_record_by_kind(actor->effects,
                                QMAJIK_EFFECT_CONFUSION) != 0) {
            do {
                direction = random_below(JUMP_RANDOM_DIRECTION_ROLL);
            } while (direction == QMAJIK_DIRECTION_CENTER);
        } else {
            direction = choose_actor_direction(actor);
        }

        if (direction != JUMP_CANCELLED_DIRECTION) {
            play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
            if (random_below(JUMP_SOUND_ROLL) < JUMP_SOUND_LIMIT)
                write_message_line(jump_whoosh_message);
            if (random_below(JUMP_TIRING_ROLL) < JUMP_TIRING_LIMIT) {
                prepend_effect_record(actor, QMAJIK_EFFECT_TIRED, 0, -1,
                                      QMAJIK_TAG_STRENGTH, 0);
                write_message_line(jump_tired_message);
            }

            power = total_actor_effect(
                             actor, QMAJIK_TAG_STRENGTH,
                             actor->stats->base_stats[
                                 QMAJIK_STRENGTH_BASE_STAT_INDEX]) /
                    JUMP_STRENGTH_DIVISOR;
            if (random_below(JUMP_FUMBLE_ROLL) >
                total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                                   actor->stats->base_stats[
                                       QMAJIK_AGILITY_BASE_STAT_INDEX]) *
                    JUMP_DEXTERITY_SCALE) {
                if (random_below(JUMP_FUMBLE_ROLL) <
                    JUMP_MINOR_FUMBLE_LIMIT)
                    --power;
                else
                    power -= JUMP_MAJOR_FUMBLE_PENALTY;
            }

            burden = actor_weight(actor);
            if (burden < JUMP_LIGHT_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE +
                               JUMP_DISPLACEMENT_SCALE;
            else if (burden < JUMP_MEDIUM_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE;
            else if (burden < JUMP_HEAVY_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE -
                               JUMP_HEAVY_DISPLACEMENT_PENALTY;
            else if (burden < JUMP_VERY_HEAVY_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE -
                               JUMP_VERY_HEAVY_DISPLACEMENT_PENALTY;
            else if (burden < JUMP_MAXIMUM_BURDEN)
                displacement = power * JUMP_DISPLACEMENT_SCALE -
                               JUMP_EXTREME_DISPLACEMENT_PENALTY;
            else
                displacement = 0;

            if (displacement > 0)
                goto jump_ready;
            write_message_line(jump_heavy_message);
        }
    }
jump_cancelled:
    return 0;

jump_ready:
    record = prepend_effect_record(actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                   displacement, 0, 0);
    record->flags |= QMAJIK_JUMP_MOVEMENT_RECORD_ACTIVE;
    row_pointer = &destination_row;
    column_pointer = &destination_column;
    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / JUMP_MAP_DISTANCE_DIVISOR, direction);
    secondary = make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        (destination_row << JUMP_DESTINATION_ROW_SHIFT) |
            destination_column,
        0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    refresh_actor_view_edges(actor);
    if (actor->row == destination_row &&
        actor->column == destination_column)
        write_message_line(jump_short_message);
    else
        write_message_line(jump_far_message);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
