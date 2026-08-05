#include "qapi.h"
#include "gstate.h"
/* Actor jump action recovered from MAJIK.EXE. */

enum jump_layout {
    JUMP_SHARED_PREFIX_BYTES = 16,
    JUMP_DIRECTION_SLOT_COUNT = 10,
    JUMP_SHARED_TO_GRID_BYTES = 208,
    JUMP_SHARED_GRID_TO_HERO_BYTES = 55,
    JUMP_PREFIX_STORAGE_BYTES = 5,
    JUMP_TOWARDS_PLAYER_STORAGE_BYTES = 19,
    JUMP_SUFFIX_STORAGE_BYTES = 7
};

enum jump_rule {
    JUMP_DIRECTION_ROLL = 9,
    JUMP_STRENGTH_DIVISOR = 3,
    JUMP_TIRING_ROLL = 20,
    JUMP_TIRING_LIMIT = 3,
    JUMP_FUMBLE_ROLL = 100,
    JUMP_DEXTERITY_SCALE = 2,
    JUMP_MINOR_FUMBLE_LIMIT = 51,
    JUMP_MAJOR_FUMBLE_PENALTY = 2,
    JUMP_LIGHT_WEIGHT_LIMIT = 20,
    JUMP_MEDIUM_WEIGHT_LIMIT = 50,
    JUMP_HEAVY_WEIGHT_LIMIT = 100,
    JUMP_VERY_HEAVY_WEIGHT_LIMIT = 175,
    JUMP_MAXIMUM_WEIGHT = 250,
    JUMP_DISTANCE_SCALE = 20,
    JUMP_HEAVY_DISTANCE_PENALTY = 20,
    JUMP_VERY_HEAVY_DISTANCE_PENALTY = 40,
    JUMP_EXTREME_DISTANCE_PENALTY = 60,
    JUMP_MAP_DISTANCE_DIVISOR = 40,
    JUMP_DESTINATION_ROW_SHIFT = 8,
    JUMP_MOVEMENT_EFFECT = 11
};


typedef qmajik_effect_record jump_record;

#define jump_map ((qmajik_index_row far *)shared_game_state.grid)

typedef qmajik_actor far *jump_actor_pointer;
typedef jump_actor_pointer far *jump_actor_table;
extern unsigned char floor_list_table;
/* +4 is the creature list table at 0x4_0ACE (catalog section 9). */
#define jump_actor_groups \
    (*(jump_actor_table *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
#ifndef __clang__
extern void update_actor_rest(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int direction_from_delta(int row_delta, int column_delta);
#endif
#ifndef __clang__
extern int total_actor_effect(qmajik_actor far *actor, int kind,
                              int statistic);
#endif
#ifndef __clang__
extern void offset_position(int row, int column,
                            int far *destination_row,
                            int far *destination_column,
                            int distance, int direction);
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern void move_actor_along_line(qmajik_actor far *actor,
                                  jump_record far *record);
#endif
#ifndef QMAJIK_NAV_TRANSLATION_UNIT
#ifndef __clang__
extern int pace_after_effects(qmajik_actor far *actor);
#endif
#endif
extern char far shared_message_buffer[];
#define jump_message_buffer shared_message_buffer

#ifdef QMAJIK_NAVIGATION_SHARED_DATA
char jump_prefix[JUMP_PREFIX_STORAGE_BYTES];
char jump_towards_player[JUMP_TOWARDS_PLAYER_STORAGE_BYTES];
char jump_suffix[JUMP_SUFFIX_STORAGE_BYTES];
#else
static char jump_prefix[] = "the ";
static char jump_towards_player[] = " jumps towards you";
static char jump_suffix[] = " jumps";
#endif

/* Make an actor jump toward its quarry, or in a random noncentral direction
   while confused.  Flying actors and actors in the second jump-suppressing
   mode refuse the action; tired actors rest instead.  An occupied landing
   direction is allowed only when the occupant is the hero.

   Strength determines the initial jump power.  A failed dexterity check
   reduces it, carried weight converts it into movement displacement, and a
   tiring roll can attach the tired effect.  The primary movement record is
   followed by a destination record containing packed row and column values;
   move_actor_along_line consumes the pair. */
int update_actor_jump(qmajik_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    jump_record far *record;
    jump_record far *secondary;
    int direction;
    register int displacement, jump_power;

    /* Preserve Turbo C's original SI/DI allocation without emitted code. */
    (void)sizeof(displacement = 0);

    if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0)
        return 0;
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0)
        return 0;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_TIRED) != 0) {
        update_actor_rest(actor);
        return 1;
    }

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        do {
            direction = random_below(JUMP_DIRECTION_ROLL);
        } while (direction == QMAJIK_DIRECTION_CENTER);
    } else {
        direction = direction_from_delta(
            (int)actor->quarry->row - (int)actor->row,
            (int)actor->quarry->column - (int)actor->column);
    }

    if (jump_actor_groups[
            jump_map[(unsigned)actor->row +
                     shared_game_state.row_steps[direction]]
                [(unsigned)actor->column +
                 shared_game_state.column_steps[direction]].creature] != 0 &&
        jump_actor_groups[
            jump_map[(unsigned)actor->row +
                     shared_game_state.row_steps[direction]]
                [(unsigned)actor->column +
                 shared_game_state.column_steps[direction]].creature] !=
            shared_game_state.hero)
        return 0;

    if (find_visible_actor(
            shared_game_state.hero->row,
            shared_game_state.hero->column,
            actor->row, actor->column) != 0) {
        strcpy(jump_message_buffer, jump_prefix);
        strcat(jump_message_buffer, describe_related_owner(actor));
        if (actor->quarry == shared_game_state.hero)
            strcat(jump_message_buffer, jump_towards_player);
        else
            strcat(jump_message_buffer, jump_suffix);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
        write_message_line(jump_message_buffer);
    }

    jump_power = total_actor_effect(actor, QMAJIK_TAG_STRENGTH,
                                    actor->stats->base_stats[
                                        QMAJIK_STRENGTH_BASE_STAT_INDEX]) /
                 JUMP_STRENGTH_DIVISOR;
    if (random_below(JUMP_TIRING_ROLL) < JUMP_TIRING_LIMIT)
        prepend_effect_record(actor, QMAJIK_EFFECT_TIRED, 0, -1,
                              QMAJIK_TAG_STRENGTH, 0);

    if (random_below(JUMP_FUMBLE_ROLL) >
        total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                           actor->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX]) *
            JUMP_DEXTERITY_SCALE) {
        if (random_below(JUMP_FUMBLE_ROLL) < JUMP_MINOR_FUMBLE_LIMIT)
            --jump_power;
        else
            jump_power -= JUMP_MAJOR_FUMBLE_PENALTY;
    }

    if (actor->shield < JUMP_LIGHT_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE +
                       JUMP_DISTANCE_SCALE;
    else if (actor->shield < JUMP_MEDIUM_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE;
    else if (actor->shield < JUMP_HEAVY_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE -
                       JUMP_HEAVY_DISTANCE_PENALTY;
    else if (actor->shield < JUMP_VERY_HEAVY_WEIGHT_LIMIT)
        displacement = jump_power * JUMP_DISTANCE_SCALE -
                       JUMP_VERY_HEAVY_DISTANCE_PENALTY;
    else if (actor->shield < JUMP_MAXIMUM_WEIGHT)
        displacement = jump_power * JUMP_DISTANCE_SCALE -
                       JUMP_EXTREME_DISTANCE_PENALTY;
    else
        displacement = 0;

    record = prepend_effect_record(actor, JUMP_MOVEMENT_EFFECT, 0,
                                   displacement, 0, 0);
    record->flags |= QMAJIK_JUMP_MOVEMENT_RECORD_ACTIVE;
    row_pointer = &destination_row;
    column_pointer = &destination_column;

    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / JUMP_MAP_DISTANCE_DIVISOR, direction);
    secondary = (jump_record far *)make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        (destination_row << JUMP_DESTINATION_ROW_SHIFT) |
            destination_column,
        0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
