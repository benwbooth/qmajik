#define QMAJIK_TURBO_CALL_HEADER "navcall.h"
#include "qapi.h"
#include "qconst.h"
#include "gstate.h"
#include "legacyio.h"
#include "gfxdata.h"
/* Original actor-navigation translation unit, recovered from
   MAJIK.EXE: umbrella that #includes the rest/jump/track/retreat
   fragments, then the parley/wound/steal/follow/wear/flight half, in
   the executable's exact emission order.  Fragment include order and
   the data definitions in navdata.c are load-bearing. */




#define actor_status rest_actor_status
#define effect_record rest_effect_record
#define actor_record rest_actor_record
#define shared_actor_state_record rest_shared_actor_state_record
/* ===== Begin inlined source: rest.c ===== */
#include "qapi.h"
#include "records.h"
#include "gstate.h"
#include "navdata.h"
/* Actor rest/recovery update recovered from MAJIK.EXE. */

enum actor_rest_rule {
    QMAJIK_HEALTH_RECOVERY_STAT = 2,
    QMAJIK_ENERGY_RECOVERY_STAT = 3,
    QMAJIK_REST_RECOVERY_DIVISOR = 6,
    QMAJIK_REST_RECOVERY_BASE = 1,
    QMAJIK_REST_RECOVERY_ROLL_FACES = 20,
    QMAJIK_REST_RECOVERY_ROLL_BELOW = 11,
    QMAJIK_REST_PACE_MULTIPLIER = 2
};

/* Per-turn rest tick.  When the actor is the hero an 11-in-20 roll
   regains hits and energy from the two recovery stats; any tiredness
   tiredness effect is removed ("you are less tired"); resting banks
   twice the usual action cost.  Gone creatures skip it. */
int update_actor_rest(qmajik_actor far *actor)
{
    qmajik_effect_record far *effect;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        if (shared_game_state.hero == actor &&
            random_below(QMAJIK_REST_RECOVERY_ROLL_FACES) <
                QMAJIK_REST_RECOVERY_ROLL_BELOW) {
            actor->stats->hit_points +=
                actor->stats->base_stats[QMAJIK_HEALTH_RECOVERY_STAT] /
                    QMAJIK_REST_RECOVERY_DIVISOR +
                QMAJIK_REST_RECOVERY_BASE;
            actor->stats->hit_points =
                actor->stats->hit_points > actor->stats->maximum_hit_points
                    ? actor->stats->maximum_hit_points
                    : actor->stats->hit_points;
            draw_hit_points(actor);

            actor->stats->mana +=
                actor->stats->base_stats[QMAJIK_ENERGY_RECOVERY_STAT] /
                    QMAJIK_REST_RECOVERY_DIVISOR +
                QMAJIK_REST_RECOVERY_BASE;
            actor->stats->mana =
                actor->stats->mana > actor->stats->maximum_mana
                    ? actor->stats->maximum_mana
                    : actor->stats->mana;
            draw_mana(actor);
        }

        if ((effect = find_record_by_kind(
                 actor->effects, QMAJIK_EFFECT_TIRED)) != 0) {
            detach_and_free_effect(actor, effect);
            if (shared_game_state.hero == actor) {
                write_message_line(less_tired_message);
                draw_hit_points(actor);
            }
        }

        actor->stored_moves +=
            pace_after_effects(actor) * QMAJIK_REST_PACE_MULTIPLIER;
        if (shared_game_state.hero == actor)
            refresh_actor_view_edges(actor);
    }
    return 1;
}
/* ===== End inlined source: rest.c ===== */
#undef shared_actor_state_record
#undef actor_record
#undef effect_record
#undef actor_status

/* ===== Begin inlined source: alconf.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Current-actor linked-target routines recovered from MAJIK.EXE. */

/* Turn tick for a creature carrying a confusion effect: while confused it
   acts randomly; otherwise, once it has a
   quarry, it attaches a wandering action with the linked-pursuit handler and
   moves toward the quarry. */
int confused_wander_or_pursue_tick(qmajik_actor far *actor,
                                   void far *record)
{
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0)
        return choose_random_action(actor, record);

    if (actor->quarry != 0) {
        record = prepend_effect_record(
            actor, QMAJIK_EFFECT_WANDERING, 0, 0,
            QMAJIK_TAG_ACTION_PHASE, QMAJIK_HANDLER_LINKED_PURSUIT);
        move_toward_linked_actor(actor, record);
        return 1;
    }
    return 0;
}
/* ===== End inlined source: alconf.c ===== */

/* ===== Begin inlined source: jump.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "navdata.h"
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
extern char far shared_message_buffer[];
#define jump_message_buffer shared_message_buffer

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
/* ===== End inlined source: jump.c ===== */

#undef QMAJIK_SEGMENT
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_NAVIGATION
/* ===== Begin inlined source: actutil.c ===== */
#include "qapi.h"
#include "gstate.h"
#if !defined(QMAJIK_SEGMENT) || \
    QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#include "statdata.h"
#endif
/* Small action and selection routines recovered from MAJIK.EXE. */


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
/* Play sound 4, place the object on the map at the position's square,
   and run its kind-0x419 chained actions. */
int apply_mode_four_action(void far *owner,
                           qmajik_item far *position)
{
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    place_on_map(position->row, position->column, owner);
    run_tag_items(owner, QMAJIK_TAG_OWNER_RELEASE);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
char cursed_item_weld_message[] = "it welds itself on, you are cursed!";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_webbed_message[] = "you are still stuck in the web";
#endif

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define active_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_HERO_POINTER_OFFSET))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Cursed-equipment message: play sound 0x13 and, when the acting
   creature is the hero, announce the weld. */
int show_if_selected_record(void)
{
    play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
    if (selected_record == active_record)
        write_message_line(cursed_item_weld_message);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Web handler: announce when the stuck creature is the hero, then
   charge it a full move's worth of banked turn credit. */
int update_active_record_value(qmajik_actor far *actor,
                               void far *unused_context)
{
    if (active_record == actor)
        write_message_line(still_webbed_message);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
enum scrambled_actor_rule {
    SCRAMBLED_ACTOR_DECISION_ROLL = 10,
    SCRAMBLED_ACTOR_IDLE_LIMIT = 6
};

/* Random turn for a scrambled actor: six times in ten do nothing,
   otherwise walk one step in a random non-5 direction (5 = stand still).
   The effect record selects this handler but does not affect the choice. */
int choose_random_action(qmajik_actor far *actor,
                         qmajik_pool_record far *unused_effect)
{
    register int action;

    if (random_below(SCRAMBLED_ACTOR_DECISION_ROLL) <
        SCRAMBLED_ACTOR_IDLE_LIMIT)
        return 0;
    do {
    } while ((action = random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
             QMAJIK_DIRECTION_CENTER);
    return try_actor_direction_fallbacks(actor, action);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS

enum protection_temperament_rule {
    PROTECTION_WARY_MINIMUM = 6,
    PROTECTION_LOW_MAXIMUM = 3
};

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_actor \
    (*(qmajik_actor far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))

/* Effect-total callback: when the acting creature ranks wary or above
   (temperament >= 6), add the protection record's magnitude, telling
   the hero when the protection is its own. */
int add_high_level_value(void far *candidate,
                         qmajik_pool_record far *record,
                         int running_total)
{
    if (selected_actor->temperament >= PROTECTION_WARY_MINIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}

/* Effect-total callback: the counterpart for acting creatures ranked
   3 or below on the chase ladder (temperament <= 3). */
int add_low_level_value(void far *candidate,
                        qmajik_pool_record far *record,
                        int running_total)
{
    if (selected_actor->temperament <= PROTECTION_LOW_MAXIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}
#endif

#undef active_record
#undef selected_record
/* ===== End inlined source: actutil.c ===== */
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: navigate.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor retreat-direction selection recovered from MAJIK.EXE. */

enum retreat_direction_rule {
    RETREAT_DIRECTION_UNSET = 0
};

/* Pick a retreat direction.  With a quarry that can currently see the
   actor, prefer the first adjacent passable square the quarry cannot
   reach with a straight path (a hiding step); otherwise step directly
   away from the quarry, or away from the hero when nothing has been
   fixed on.  The pick is handed to the fallback ladder, which veers
   around blocked squares. */
void choose_retreat_direction(qmajik_actor far *actor)
{
    register int direction;
    register int candidate;

    if (actor->quarry != 0) {
        direction = RETREAT_DIRECTION_UNSET;
        if (find_visible_actor(actor->quarry->row,
                               actor->quarry->column,
                               actor->row, actor->column) != 0) {
            for (candidate = QMAJIK_DIRECTION_SOUTHWEST;
                 candidate < QMAJIK_DIRECTION_TABLE_ENTRIES; ++candidate) {
                if (candidate != QMAJIK_DIRECTION_CENTER &&
                    cell_accepts_object(
                        actor->row +
                            shared_game_state.row_steps[candidate],
                        actor->column +
                            shared_game_state.column_steps[candidate]) !=
                        0 &&
                    can_see_coordinate(
                        actor->quarry,
                        actor->row +
                            shared_game_state.row_steps[candidate],
                        actor->column +
                            shared_game_state.column_steps[candidate]) ==
                        0) {
                    direction = candidate;
                    break;
                }
            }
        }
        if (direction == RETREAT_DIRECTION_UNSET)
            direction = direction_from_delta(
                actor->row - actor->quarry->row,
                actor->column - actor->quarry->column);
    } else {
        direction = direction_from_delta(
            actor->row - shared_game_state.hero->row,
            actor->column - shared_game_state.hero->column);
    }
    try_actor_direction_fallbacks(actor, direction);
}
/* ===== End inlined source: navigate.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_NAVIGATION
/* ===== Begin inlined source: recutil.c ===== */
#include "qapi.h"
#include "actors.h"
#include "bestdata.h"
/* Health banding, descriptor-table counts, and item-mark sweeps
   recovered from MAJIK.EXE. */

typedef qmajik_actor band_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Split the creature's maximum hit points into five equal bands and
   return which band (0 full .. 4 nearly dead) its current hits sit in. */
int value_band(band_record far *record)
{
    int step;
    int band;

    step = record->stats->maximum_hit_points / 5;
    for (band = 0; band < 5; ++band) {
        if (record->stats->hit_points <=
                record->stats->maximum_hit_points - step * band &&
            record->stats->maximum_hit_points - (band + 1) * step <=
                record->stats->hit_points)
            return band;
    }
    return 0;
}
#endif
#endif

/* 33-byte variant descriptor (catalog 7); the enchantment list. */
struct sequence_record {
    char before_armour_dice[4];  /* +0x00 no reader recovered here */
    int armour_count;            /* +0x04 armour dice count */
    int armour_faces;            /* +0x06 armour dice faces */
    int armour_base;             /* +0x08 armour dice base */
    char before_rank[8];         /* +0x0a no reader recovered here */
    unsigned char rank;          /* +0x12 rank gate */
    unsigned char grade;         /* +0x13 copied onto made items */
    unsigned char appearance;    /* +0x14 copied onto made items */
    int far *enchantments;       /* +0x15 enchantment-id list, or null */
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_WORLD_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Count the descriptor's enchantment ids (image 0xE259; the factory's
   count_paired_entries): a zero word ends each group, a second zero
   word is skipped. */
int count_value_pairs(struct sequence_record far *record)
{
    int far *list_cursor;
    int count;

    if (record->enchantments == 0)
        return 0;
    list_cursor = record->enchantments;
    count = 0;
    while (*list_cursor != 0) {
        ++list_cursor;
        ++count;
        if (*list_cursor == 0)
            ++list_cursor;
    }
    return count;
}
#endif

/* 33-byte variant descriptor (catalog 7); the property list. */
struct grouped_sequence_record {
    char before_armour_dice[4];  /* +0x00 no reader recovered here */
    int armour_count;            /* +0x04 armour dice count */
    int armour_faces;            /* +0x06 armour dice faces */
    int armour_base;             /* +0x08 armour dice base */
    char before_rank[8];         /* +0x0a no reader recovered here */
    unsigned char rank;          /* +0x12 rank gate */
    unsigned char grade;         /* +0x13 copied onto made items */
    unsigned char appearance;    /* +0x14 copied onto made items */
    void far *enchantments;      /* +0x15 enchantment list, or null */
    int far *properties;         /* +0x19 property-id groups; zero words end them */
};

/* Ten-byte property entry (catalog 7, table at 0x41156). */
struct sequence_kind {
    int kind;          /* +0x00 property kind word */
    int into_handler;  /* +0x02 handler number the property writes */
    int into_tag;      /* +0x04 tag the property writes */
    int rank;          /* +0x06 rank gate; doubles as the property magnitude */
    int chain;         /* +0x08 follow-on property word */
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
struct sequence_kind property_table[1];
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Count the descriptor's property groups whose first property passes
   the rank gate (image 0xE2E3; the factory's count_groups_within_rank).
   Groups are zero-word separated runs of property ids. */
int count_rank_groups_within(struct grouped_sequence_record far *record,
                          int maximum_level)
{
    int far *list_cursor;
    struct sequence_kind far *kind;
    int count;

    if (record->properties == 0)
        return 0;
    list_cursor = record->properties;
    if (*list_cursor == 0)
        return 0;
    count = 0;
    while (*list_cursor != 0) {
        kind = (struct sequence_kind far *)property_table + *list_cursor;
        if (kind->rank > maximum_level)
            break;
        ++count;
        while (*list_cursor != 0)
            ++list_cursor;
        ++list_cursor;
    }
    return count;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Word offset of the wanted property group inside the descriptor's
   property list (image 0xE35D; the factory's position_of_group). */
int rank_group_offset(struct grouped_sequence_record far *record,
                          int wanted_group)
{
    int far *list_cursor;
    int offset;
    int group;

    if (record->properties != 0) {
        list_cursor = record->properties;
        if (*list_cursor != 0) {
            offset = 0;
            group = 1;
            while (*list_cursor != 0) {
                if (group == wanted_group)
                    return offset;
                while (*list_cursor != 0) {
                    ++offset;
                    ++list_cursor;
                }
                ++offset;
                ++group;
                ++list_cursor;
            }
        }
    }
    return 0;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Clear bit 0x4 of the flag word on every item the creature carries:
   the whole pack chain, then each of the sixteen slot chains. */
int clear_node_marks(qmajik_actor far *record)
{
    qmajik_item far *node;
    qmajik_item far * far *group;
    int index;

    for (node = record->inventory; node != 0; node = node->next)
        node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
    if (record->equipment_slots != 0) {
        group = record->equipment_slots;
        for (index = 0; index < 16; ++index) {
            for (node = *group; node != 0; node = node->next)
                node->flags &= QMAJIK_CLEAR_WORD_BIT_2_MASK;
            ++group;
        }
    }
    return 0;
}
#endif

typedef qmajik_effect_owner filter_record;

/* One slot of the collected table: the record found and a mark word. */
struct filter_result {
    qmajik_effect_record far *node;
    int mark;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
#define collected_list (*(struct filter_result near (*)[21])((unsigned char near *)&bestiary_data + 13764))

/* Collect up to twenty eligible records (kind bit 0x8000 set) whose
   quality bits cover the requested mask, zero-terminating the table.
   The visit counter is kept but never read -- a recovered artifact. */
int collect_filter_nodes(filter_record far *record, unsigned mask)
{
    qmajik_effect_record far *node;
    int visited;
    int count;

    node = (qmajik_effect_record far *)record->effects;
    visited = 0;
    count = visited;
    while (node != 0 && count < 20) {
        if ((node->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            (QMAJIK_EFFECT_UNSIGNED_STRENGTH(node) & mask) == mask) {
            collected_list[count].node = node;
            collected_list[count].mark = 0;
            ++count;
        }
        node = node->next;
        ++visited;
    }
    collected_list[count].node = 0;
    collected_list[count].mark = 0;
    return count;
}
#endif
#endif
/* ===== End inlined source: recutil.c ===== */
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: track.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "navdata.h"
/* Shopkeeper customer tracking recovered from MAJIK.EXE. */

enum shopkeeper_tracking_rule {
    SHOPKEEPER_GREETING_DISTANCE_LIMIT = 5,
    SHOPKEEPER_WARNING_DISTANCE_LIMIT = 6,
    SHOPKEEPER_TOWNSFOLK_KIND = 0,
    SHOPKEEPER_GUARD_VARIANT = 16
};

/* +0x143 is the hero pointer (0x4_06B3, catalog section 11). */
#define current_actor shared_game_state.hero
/* +0x13f is the live-creature chain head (0x4_06AF). */
#define active_actor_head shared_game_state.creature_list
#define repair_tracking_actor(actor)                                  \
    clear_node_marks((struct node_groups far *)(actor))
extern char far shared_message_buffer[];
#define tracking_message_buffer shared_message_buffer

/* Shopkeeper turn: while the hero is in sight and within four squares,
   greet him once (attaching the kind-0x88 watch record) and mark him
   (mode bit 2).  Once watched, search the hero's inventory and sixteen
   equipment slots for unpaid stock (item flag bit 4): holding some
   within six squares draws a warning; holding some farther away calls
   the guards - every never-noticing townsfolk of variant 0x10 on the
   live chain is roused and fixed on the hero, and the shop marks are
   cleared.  A customer who left empty-handed just loses the watch. */
int shopkeeper_track_customer(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_item far * far *slot;
    void far *record;
    qmajik_actor far *cursor;
    register int found;
    register int index;

    actor->stored_moves += pace_after_effects(actor);

    if (find_visible_actor(actor->row, actor->column,
                           current_actor->row, current_actor->column) != 0 &&
        __abs__(actor->row - current_actor->row) <
            SHOPKEEPER_GREETING_DISTANCE_LIMIT &&
        __abs__(actor->column - current_actor->column) <
            SHOPKEEPER_GREETING_DISTANCE_LIMIT) {
        current_actor->modes |= QMAJIK_CREATURE_SHOP_RESTRICTED;
        record = find_record_by_kind(
            actor->effects, QMAJIK_EFFECT_SHOPKEEPER_WATCH);
        if (record != 0)
            return 1;
        prepend_effect_record(
            actor, QMAJIK_EFFECT_SHOPKEEPER_WATCH, 0, 0, 0, 0);
        write_message_line(tracking_created_message);
        return 1;
    }

    record = find_record_by_kind(
        actor->effects, QMAJIK_EFFECT_SHOPKEEPER_WATCH);
    if (record != 0) {
        found = 0;
        item = current_actor->inventory;
        while (item != 0) {
            if ((item->flags & QMAJIK_ITEM_SHOP_STOCK) != 0) {
                found = 1;
                break;
            }
            item = item->next;
        }

        if (found == 0 && current_actor->equipment_slots != 0) {
            slot = current_actor->equipment_slots;
            for (index = 0; index < QMAJIK_EQUIPMENT_SLOT_COUNT; ++index) {
                item = *slot;
                while (item != 0) {
                    if ((item->flags & QMAJIK_ITEM_SHOP_STOCK) != 0) {
                        found = 1;
                        break;
                    }
                    item = item->next;
                }
                if (found != 0)
                    break;
                ++slot;
            }
        }

        if (found != 0) {
            if (__abs__(actor->row - current_actor->row) <
                    SHOPKEEPER_WARNING_DISTANCE_LIMIT &&
                __abs__(actor->column - current_actor->column) <
                    SHOPKEEPER_WARNING_DISTANCE_LIMIT) {
                strcpy(tracking_message_buffer, tracking_subject_prefix);
                strcat(tracking_message_buffer,
                       describe_related_owner(current_actor));
                strcat(tracking_message_buffer, tracking_subject_suffix);
                write_message_line(tracking_message_buffer);
                write_message_line(tracking_visible_message);
                return 1;
            }

            current_actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
            write_message_line(tracking_lost_message);
            actor->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
            detach_and_free_effect(actor, record);

            cursor = active_actor_head;
            while (cursor != 0) {
                if (cursor->kind_index == SHOPKEEPER_TOWNSFOLK_KIND &&
                    cursor->variant == SHOPKEEPER_GUARD_VARIANT) {
                    set_record_state(cursor, QMAJIK_CREATURE_HUNTING);
                    cursor->quarry = current_actor;
                    cursor->modes &= QMAJIK_CLEAR_BYTE_BIT_0_MASK;
                }
                cursor = cursor->next;
            }
            repair_tracking_actor(current_actor);
        } else if (__abs__(actor->row - current_actor->row) >
                       SHOPKEEPER_WARNING_DISTANCE_LIMIT ||
                   __abs__(actor->column - current_actor->column) >
                       SHOPKEEPER_WARNING_DISTANCE_LIMIT) {
            current_actor->modes &= QMAJIK_CLEAR_BYTE_BIT_2_MASK;
            if (record != 0)
                detach_and_free_effect(actor, record);
        }
    }
    return 1;
}
/* ===== End inlined source: track.c ===== */

#define actor_record fallback_actor_record
#define direction_neighbors fallback_direction_neighbors
#define shared_direction_state_record fallback_shared_direction_state_record
/* ===== Begin inlined source: dirtry.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor-direction fallback search recovered from MAJIK.EXE. */

#define update_actor_state(actor)                                     \
    update_actor_rest((struct rest_actor_record far *)(actor))

/* Step ladder: try the wanted direction, then veer 45, 90 and 135
   degrees right and left of it in turn.  An actor boxed in on all
   seven bearings rests instead.  (direction is volatile so it stays
   addressable, matching the original code.) */
int try_actor_direction_fallbacks(qmajik_actor far *actor,
                                  int volatile direction)
{
    register int step_result;
    register int next_direction;

    step_result = object_attempt_step(actor, direction);
    if (step_result == 0) {
        step_result = object_attempt_step(
            actor, shared_game_state.direction_turns[direction].right_turn);
        if (step_result == 0)
            step_result = object_attempt_step(
                actor, shared_game_state.direction_turns[direction].left_turn);
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].right_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].right_turn);
        }
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].left_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].left_turn);
        }
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].right_turn;
            next_direction =
                shared_game_state.direction_turns[next_direction].right_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].right_turn);
        }
        if (step_result == 0) {
            next_direction =
                shared_game_state.direction_turns[direction].left_turn;
            next_direction =
                shared_game_state.direction_turns[next_direction].left_turn;
            step_result = object_attempt_step(
                actor,
                shared_game_state.direction_turns[next_direction].left_turn);
        }
    }
    if (step_result == 0)
        update_actor_state(actor);
    return 1;
}
/* ===== End inlined source: dirtry.c ===== */
#undef shared_direction_state_record
#undef direction_neighbors
#undef actor_record

/* The first half's fragment macros must not leak into the parley half. */
#undef current_actor
#undef active_actor_head
#undef selected_record
#undef active_record
#undef selected_actor
#undef shared_actor_state
#undef jump_actor_groups
#undef jump_message_buffer
#undef tracking_message_buffer
#undef shared_direction_state
#undef shared_navigation_state

extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char master_variant_table_end;
extern char near shared_message_buffer[];

/* Common declarations whose callers use different recovered structure tags. */

/* ===== Begin inlined source: recdelta.c ===== */
/* Segment-0x2844 instantiation of the shared wrapper fragment,
   recovered from MAJIK.EXE. */
/* Record-to-record direction calculation wrapper. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_NAVIGATION
/* ===== Begin inlined source: recops.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Effect-handler wrappers around record creation and dispatch
   recovered from MAJIK.EXE. */

typedef qmajik_actor positioned_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
/* Compute the compass direction from one record's square to another's;
   the result is discarded here. */
QMAJIK_RECORD_DELTA_RETURN apply_record_delta(
    positioned_record far *from, positioned_record far *to)
{
    QMAJIK_RETURN_RECORD_DELTA(direction_from_delta(
        (unsigned)to->row - (unsigned)from->row,
        (unsigned)to->column - (unsigned)from->column));
}
#endif

/* A twenty-byte pool record seen as its ten words (catalog 1): word 4
   is the kind, 5 the handler, 7 the tag, 8 the strength, 9 the
   magnitude; words 0..3 are the two chain links. */
struct allocated_words {
    int words[10];
};


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Allocate a pool record and fill its header (image 0x21C29; catalog
   MAKE_RECORD), clearing both chain links. */
void far *make_record(kind, strength, magnitude, tag, handler)
int kind;
int strength;
int magnitude;
int tag;
int handler;
{
    struct allocated_words far *record;

    record = allocate_pool_record();
    record->words[4] = kind;
    record->words[8] = strength;
    record->words[9] = magnitude;
    record->words[7] = tag;
    record->words[5] = handler;
    record->words[1] = 0;
    record->words[0] = 0;
    record->words[3] = 0;
    record->words[2] = 0;
    return record;
}
#endif
#endif

typedef qmajik_actor targeted_record;


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_PARLEY
/* A creature's stealth (image 0x34F95; catalog STEALTH): the stealth
   trait byte plus the total of its kind-0x410 effects. */
int effective_seeing(targeted_record far *record)
{
    register int effective_concealment;

    effective_concealment = record->stats->stealth;
    effective_concealment = total_actor_effect(
        record, QMAJIK_TAG_SEEING, effective_concealment);
    return effective_concealment;
}
#endif

/* Contextual name for the canonical value-carrying effect. */
typedef qmajik_effect_record value_record;

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Attach an item-use action effect carrying the
   source record's magnitude. */
int create_record_effect(void far *owner,
                         value_record far *record)
{
    attach_item_effect(
        owner, QMAJIK_EFFECT_ITEM_USE_ACTION, 0, record->magnitude,
        QMAJIK_TAG_ITEM_USE, QMAJIK_HANDLER_ITEM_USE_ACTION);
    return 0;
}
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_TERTIARY
/* Definition-handler wrapper: dispatch the item action for the acting
   creature (DGROUP+0x135, 0x406A5); the target words pushed by the
   dispatch are unread, the item pointer words are forwarded. */
int dispatch_acting_item_success(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS

/* Same success-reporting dispatch, emitted in the item-effect segment. */
int dispatch_acting_item_success_alt(void far *unused_target,
                                     qmajik_item far *item)
{
    dispatch_item_action(
        *(void far **)(QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET),
        item);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define acting_creature \
    (*(void far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The zero-returning sibling of the wrappers above. */
int dispatch_acting_item_failure(void far *unused_target,
                                 qmajik_item far *item)
{
    dispatch_item_action(acting_creature, item);
    return 0;
}
#undef acting_creature
#endif


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMBAT
enum guarded_effect_rule {
    GUARDED_EFFECT_MASTER_INDEX = 20
};

/* Unless the creature is gone, attach master variant 20 with the
   pre-action tag and guarded-effect handler, carrying the source record's
   magnitude. */
int apply_guarded_effect(qmajik_actor far *record,
                         value_record far *source_effect)
{
    if ((record->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;
    prepend_effect_record(
        record, QMAJIK_MASTER_VARIANT_KIND(GUARDED_EFFECT_MASTER_INDEX), 0,
        source_effect->magnitude, QMAJIK_TAG_PRE_ACTION_PHASE,
        QMAJIK_HANDLER_GUARDED_EFFECT);
    return 0;
}
#endif
/* ===== End inlined source: recops.c ===== */
/* ===== End inlined source: recdelta.c ===== */
/* ===== Begin inlined source: talkcmd.c ===== */
#include "qapi.h"
#include "items.h"
#include "gstate.h"
#include "legacyio.h"
#include "navdata.h"
#include "gfxdata.h"
#include "itemfar.h"
#include "msgbuf.h"
/* Monster parley command. Recovered from MAJIK.EXE. */
/* 'h' parley command (talk to a monster) recovered from MAJIK.EXE. */

enum parley_layout_rule {
    PARLEY_KIND_PREFIX_BYTES = 5,
    PARLEY_GRID_TO_HERO_BYTES = 55,
    PARLEY_DISPLAY_PREFIX_BYTES = 2443,
    PARLEY_MESSAGE_METRICS_BYTES = 16,
    PARLEY_MORE_COLOUR_BYTES = 4,
    PARLEY_MOOD_COUNT = 11,
    PARLEY_STANDARD_ACTION_COUNT = 5,
    PARLEY_SHOP_ACTION_COUNT = 8,
    PARLEY_NUMBER_BUFFER_BYTES = 6,
    PARLEY_SPELL_LIST_ENTRIES = 47,
    PARLEY_SPELLBOOK_DEFINITION_OFFSET = 16094,
    PARLEY_SPELLBOOK_PAGE_OFFSET = 16083,
    PARLEY_CLASS_POINTER_TABLE_OFFSET = 16765,
    PARLEY_CREATURE_LIST_ANCHOR_DELTA = 4,
    PARLEY_FIELD_LIST_ANCHOR_DELTA = 8
};

typedef enum parley_disposition {
    PARLEY_DISPOSITION_HOSTILE = 0,
    PARLEY_DISPOSITION_FREE_ATTACK = 1,
    PARLEY_DISPOSITION_BREAKS_OFF = 2,
    PARLEY_DISPOSITION_NEUTRAL = 5,
    PARLEY_DISPOSITION_MAXIMUM = 10
} parley_disposition;

enum parley_rule {
    PARLEY_TOWNSFOLK_KIND = 0,
    PARLEY_MAXIMUM_DISTANCE = 1,
    PARLEY_LOW_TEMPERAMENT = 0,
    PARLEY_HIGH_TEMPERAMENT = 6,
    PARLEY_HERO_LOW_LIMIT = 3,
    PARLEY_HERO_HIGH_LIMIT = 5,
    PARLEY_ALWAYS_HOSTILE_TEMPERAMENT = 8,
    PARLEY_MINIMUM_INTELLIGENCE = 10,
    PARLEY_FIRST_OPTION_ROW = 2,
    PARLEY_SCREEN_ROW_COUNT = 16,
    PARLEY_SPLASH_COLOUR = 2,
    PARLEY_INFORMATION_ROLL_FACES = 20,
    PARLEY_INFORMATION_ROLL_UNDER = 10,
    PARLEY_ATTACK_STAT_LIMIT = 14,
    PARLEY_ATTACK_STAT_MULTIPLIER = 2,
    PARLEY_RIPOFF_STAT_MULTIPLIER = 3,
    PARLEY_STEAL_UNNOTICED_AT = 16,
    PARLEY_CAUGHT_ROLL_UNDER = 2,
    PARLEY_SEEN_ROLL_FACES = 10,
    PARLEY_SEEN_ROLL_UNDER = 7,
    PARLEY_GIFT_LEVEL_LIMIT = -7,
    PARLEY_GIFT_LEVEL_VALUE = 50,
    PARLEY_GIFT_BASE_VALUE = 10,
    PARLEY_FOLLOWER_EVENT_KIND = 147,
    PARLEY_FOLLOWER_BASE_MAGNITUDE = 400,
    PARLEY_WHEEDLE_ROLL_UNDER = 3,
    PARLEY_ENCHANTMENT_VALUE = 500,
    PARLEY_ENCHANTMENT_PRICE_DIVISOR = 3,
    PARLEY_UNKNOWN_ITEM_LEVEL_MARGIN = 5,
    PARLEY_SELL_PRICE_DIVISOR = 2,
    PARLEY_DECIMAL_RADIX = 10,
    PARLEY_TEACHER_LEVEL_DIVISOR = 3,
    PARLEY_FIRST_SPELL_LEVEL = 1,
    PARLEY_SPELL_LEVEL_END = 8,
    PARLEY_MAXIMUM_SPELL_LEVEL = 7,
    PARLEY_ESCAPE_KEY = 27
};

enum parley_recruitment_duration {
    PARLEY_MUCH_WEAKER_LEVEL_LIMIT = -5,
    PARLEY_WEAKER_LEVEL_LIMIT = -1,
    PARLEY_STRONGER_LEVEL_LIMIT = 1,
    PARLEY_MUCH_STRONGER_LEVEL_LIMIT = 5,
    PARLEY_MUCH_WEAKER_DURATION = 6000,
    PARLEY_WEAKER_DURATION = 5000,
    PARLEY_PEER_DURATION = 4000,
    PARLEY_STRONGER_DURATION = 3000,
    PARLEY_MUCH_STRONGER_DURATION = 1000
};

enum parley_profession_variant {
    PARLEY_ARCANE_CLASS_2 = 2,
    PARLEY_ARCANE_CLASS_3 = 3,
    PARLEY_DIVINE_CLASS_6 = 6,
    PARLEY_ARCANE_CLASS_7 = 7,
    PARLEY_ARCANE_CLASS_8 = 8,
    PARLEY_ARCANE_CLASS_9 = 9,
    PARLEY_DIVINE_CLASS_12 = 12,
    PARLEY_DIVINE_CLASS_14 = 14,
    PARLEY_DIVINE_CLASS_15 = 15,
    PARLEY_SHOPKEEPER_VARIANT = 17,
    PARLEY_SHARED_CLASS_20 = 20,
    PARLEY_ARCANE_CLASS_21 = 21,
    PARLEY_DIVINE_CLASS_22 = 22,
    PARLEY_DIVINE_CLASS_23 = 23
};

#define PARLEY_CLEAR_SHOP_STOCK_MASK 0xfffbU

/*
 * Effect/pool record hanging off a creature's or item's chain
 * (catalog section 1).  Kinds met here: 0x6d parley temper (magnitude
 * = disposition 0..10), 0x84 shop credit (magnitude = gold), 0x80 the
 * factory's inversion mark, 10 quantity; a kind with the top bit
 * (0x8000) set is an enchantment indexing the master variant table.
 */
typedef qmajik_effect_record parley_record;

/* Item variant descriptor, 33 bytes (catalog section 7); parley reads
   only the base gold value. */
/* Item kind entry, 11 bytes (catalog section 7). */
/*
 * Master variant-table entry, 33 bytes (0x4_CA50, catalog section 7),
 * viewed as a spell: its level names the spellbook page, and the
 * strength/handler words are copied into the granted spell record.
 */
struct parley_spell_definition {
    char entry_head[QMAJIK_MASTER_HEADER_BYTES]; /* +0x00: leading word */
    unsigned char level;            /* +0x02: spell level (1..7 = spellbook page) */
    char entry_detail;              /* +0x03 */
    unsigned char glyph;            /* +0x04: the entry's glyph */
    char far *name;                 /* +0x05: spell name */
    unsigned int expiry_flags;      /* +0x09: expiry flag word */
    int strength;                   /* +0x0b: strength word the grant copies */
    int handler;                    /* +0x0d: handler word the grant copies */
    char entry_tail[QMAJIK_MASTER_DISPATCH_BYTES]; /* +0x0f: dispatch fields */
};

#define parley_map ((qmajik_index_row far *)shared_game_state.grid)

/*
 * View of the display setup block at 0x5_1940 (catalog section 12),
 * anchored below the video-class byte the code calls video_class.
 */
struct parley_display_constants {
    char display_setup_head[PARLEY_DISPLAY_PREFIX_BYTES]; /* glyphs and view frame */
    int step_across;                     /* +0x98b: pixel step across per square (0x5_22CB) */
    char message_metrics[PARLEY_MESSAGE_METRICS_BYTES]; /* message layout and colours */
    int text_colour;                    /* +0x99d: text colour (0x5_22DD) */
    char more_colour_words[PARLEY_MORE_COLOUR_BYTES]; /* second/step colours */
    int step_down;                    /* +0x9a3: pixel step down per square/menu row (0x5_22E3) */
};

/* The spellbook's and the spellbook page's 11-byte kind entries inside
   the item factory data (item_definition_data = 0x4_0AE0). */
#define spellbook_definition \
    (*(qmajik_item_kind far *) \
        (&item_definition_data + PARLEY_SPELLBOOK_DEFINITION_OFFSET))
#define spellbook_page_definition \
    (*(qmajik_item_kind far *) \
        (&item_definition_data + PARLEY_SPELLBOOK_PAGE_OFFSET))
/* Per-class kind-table pointers (the class-tables region the catalog
   places at 0x4_4C67, section 7). */
#define definition_groups \
    ((qmajik_item_kind far * far *) \
        (&item_definition_data + PARLEY_CLASS_POINTER_TABLE_OFFSET))
/* The master variant table (0x4_CA50), addressed off master_variant_table_end. */
#define spell_definitions \
    ((struct parley_spell_definition far *) \
        (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
typedef qmajik_actor far * far *parley_actor_table;
typedef parley_record far * far *parley_field_table;
/* +4 / +8 are the creature and record list tables at 0x4_0ACE and
   0x4_0AD2 (catalog section 9). */
#define parley_actor_lists \
    (*(parley_actor_table far *) \
        (&floor_list_table + PARLEY_CREATURE_LIST_ANCHOR_DELTA))
#define parley_field_lists \
    (*(parley_field_table far *) \
        (&floor_list_table + PARLEY_FIELD_LIST_ANCHOR_DELTA))
/* video_class is the video-class byte at 0x5_22B1 (catalog 12). */
#define display_constants \
    (*(struct parley_display_constants far *) \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define message_buffer ((char far *)shared_message_buffer)

#define parley_hands(actor) \
    ((qmajik_equipped_hands far *)(actor)->equipment_slots)


int parley_spell_endowment(qmajik_actor far *teacher,
                           qmajik_actor far *student,
                           int level_difference);

/* The 'h' (parley) command.  Picks an adjacent monster and checks it
   will talk: not self, within one square, temperaments compatible (a
   rank-8 target attacks instead), no kind-0x98 muffling field on the
   actor's square, and effective intelligence (tag 0x41b) at least 10.
   The target's kind-0x6d temper record carries its disposition (0..10
   into the mood table); below 2 the parley breaks off, at 0 the
   monster attacks.  The menu then loops: (a)ttack, (g)ive, (w)heedle,
   (r)ipoff, (i)nformation, plus (b)uy / (s)ell / (c)redit when the
   target is a shopkeeper (townsfolk variant 0x11) trading against its
   kind-0x84 credit record; disposition drifts with each choice.  A
   generous enough gift can recruit the monster: the kind-0x58/0x59
   follower records are attached and a kind-0x93 expiry event is
   scheduled, running longer the stronger the recruit compared to the
   giver.  Returns 1 when the attempt consumed the turn. */
int parley_with_monster(qmajik_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    qmajik_actor far *target;
    parley_record far *disposition_effect;
    parley_record far *follower_position_effect;
    parley_record far *current_effect;
    qmajik_item far *selected_item;
    int level_difference;
    int gift_result;
    int selection_index;
    int input_or_charisma;
    int item_count;
    int available_action_count;
    int purchase_answer;
    int rumor_already_given;
    qmajik_item_kind far *item_definition;
    qmajik_item_variant far *item_descriptor;
    char number_buffer[PARLEY_NUMBER_BUFFER_BYTES];
    char far *moods[PARLEY_MOOD_COUNT] = {
        parley_mood_prepared, parley_mood_angry, parley_mood_peeved,
        parley_mood_unhappy, parley_mood_irritated,
        parley_mood_noncommittal, parley_mood_more_pleased,
        parley_mood_optimistic, parley_mood_friendlier,
        parley_mood_cooperative, parley_mood_beneficiant
    };
    char far *actions[PARLEY_SHOP_ACTION_COUNT] = {
        parley_option_attack, parley_option_give, parley_option_wheedle,
        parley_option_ripoff, parley_option_information,
        parley_option_buy, parley_option_sell, parley_option_credit
    };
    /* Turbo C narrows this enum type and changes the recovered stack frame,
       so the runtime value keeps its original int representation. */
    register int disposition;
    register int item_value;

    row_pointer = &row;
    column_pointer = &column;
    rumor_already_given = 0;
    write_message_line(parley_select);
    pick_map_target(actor, row_pointer, column_pointer);
    target = parley_actor_lists[
        parley_map[*row_pointer][*column_pointer].creature];
    if (target == 0) {
        write_message_line(parley_no_monster);
        goto failed;
    }
    if (target == actor) {
        write_message_line(parley_self);
        goto failed;
    }
    if ((int)target->row - (int)actor->row > PARLEY_MAXIMUM_DISTANCE ||
        (int)target->column - (int)actor->column >
            PARLEY_MAXIMUM_DISTANCE) {
        write_message_line(parley_too_far);
        goto failed;
    }
    if ((actor->temperament == PARLEY_LOW_TEMPERAMENT &&
         shared_game_state.hero->temperament > PARLEY_HERO_HIGH_LIMIT) ||
        (actor->temperament == PARLEY_HIGH_TEMPERAMENT &&
         shared_game_state.hero->temperament < PARLEY_HERO_LOW_LIMIT) ||
        target->temperament == PARLEY_ALWAYS_HOSTILE_TEMPERAMENT) {
        write_message_line(parley_refused);
        goto failed;
    }
    if (find_record_by_kind(
            parley_field_lists[
                parley_map[actor->row][actor->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
        write_message_line(parley_silence);
        goto failed;
    }

    if (target->kind_index == 0 &&
        target->variant == PARLEY_SHOPKEEPER_VARIANT)
        available_action_count = PARLEY_SHOP_ACTION_COUNT;
    else
        available_action_count = PARLEY_STANDARD_ACTION_COUNT;

    if ((disposition_effect =
             find_record_by_kind(target->effects,
                                 QMAJIK_EFFECT_PARLEY_TEMPER)) != 0)
        disposition = disposition_effect->magnitude;
    else
        disposition = PARLEY_DISPOSITION_NEUTRAL;

    if (disposition < PARLEY_DISPOSITION_BREAKS_OFF) {
        write_message_line(parley_angry);
        if (disposition == PARLEY_DISPOSITION_HOSTILE)
            target->quarry = actor;
        actor->stored_moves += pace_after_effects(actor);
        if (disposition_effect == 0)
            prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                  0, disposition, 0, 0);
        else
            disposition_effect->magnitude = disposition;
        goto succeeded;
    }

    if (total_actor_effect(target, QMAJIK_TAG_INTELLIGENCE,
                           target->stats->base_stats[
                               QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) <
            PARLEY_MINIMUM_INTELLIGENCE) {
        write_message_line(parley_too_dumb);
        goto spend_turn;
    }

    write_message_line(parley_success);
    copy_visible_terrain(PARLEY_SCREEN_ROW_COUNT);

    item_value = 0;
parley_menu:
    clear_screen_rows(PARLEY_SCREEN_ROW_COUNT);
    moveto(display_constants.step_across,
           display_constants.step_down);
    sprintf(message_buffer, parley_title);
    draw_game_text(display_constants.text_colour, message_buffer);
    play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
    show_splash_art(PARLEY_SPLASH_COLOUR);
    if (available_action_count > PARLEY_STANDARD_ACTION_COUNT)
        write_message_line(parley_shopkeeper);

    selection_index = 0;
    while (selection_index < available_action_count) {
        moveto(
            display_constants.step_across,
            (selection_index + PARLEY_FIRST_OPTION_ROW) *
                display_constants.step_down +
                display_constants.step_down);
        sprintf(message_buffer, actions[selection_index]);
        draw_game_text(display_constants.text_colour, message_buffer);
        ++selection_index;
    }

    strcpy(message_buffer, parley_mood_prefix);
    strcat(message_buffer, moods[disposition]);
    if (disposition < PARLEY_DISPOSITION_BREAKS_OFF) {
        strcat(message_buffer, parley_breaks_off);
        if (disposition < PARLEY_DISPOSITION_FREE_ATTACK) {
            target->modes &= QMAJIK_CREATURE_CAN_NOTICE_MASK;
            set_record_state(target, QMAJIK_CREATURE_HUNTING);
            target->quarry = actor;
            strcat(message_buffer, parley_attacks);
        }
        if (disposition_effect == 0)
            prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                  0, disposition, 0, 0);
        write_message_line(message_buffer);
        write_message_line(parley_continue);
        read_and_echo_key();
        redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
    } else
        goto continue_parley;

spend_turn:
    actor->stored_moves += pace_after_effects(actor);
    goto succeeded;

continue_parley:
    strcat(message_buffer, parley_prompt);
    write_message_line(message_buffer);
    input_or_charisma = read_key_code();

    switch (input_or_charisma) {
    case PARLEY_ESCAPE_KEY:
        redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
        actor->stored_moves += pace_after_effects(actor);
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        if (current_effect == 0)
            goto succeeded;
        give_parley_change(actor, current_effect->magnitude);
        write_message_line(parley_change);
        detach_and_free_effect(target, current_effect);
        goto succeeded;

    case 'i':
        if (random_below(PARLEY_INFORMATION_ROLL_FACES) <
                PARLEY_INFORMATION_ROLL_UNDER &&
            rumor_already_given == 0) {
            write_message_line(show_random_rumor());
            rumor_already_given = 1;
        } else {
            write_message_line(parley_information_refused);
        }
        goto parley_menu;

    case 'a':
        if (target->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX] >
                PARLEY_ATTACK_STAT_LIMIT ||
            random_below(QMAJIK_PERCENT_ROLL_FACES) <
                (int)target->stats->base_stats[
                    QMAJIK_AGILITY_BASE_STAT_INDEX] *
                    PARLEY_ATTACK_STAT_MULTIPLIER) {
            write_message_line(parley_attack_failed);
            disposition = 0;
            if (disposition_effect == 0) {
create_hostile_record:
                prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                      0, disposition, 0, 0);
                goto make_hostile;
            }
            goto update_hostile_record;
        }
        write_message_line(parley_free_attack);
        target->stored_moves += pace_after_effects(target);
        disposition = PARLEY_DISPOSITION_FREE_ATTACK;
        if (disposition_effect == 0)
            prepend_effect_record(target, QMAJIK_EFFECT_PARLEY_TEMPER,
                                  0, disposition, 0, 0);
        else
            disposition_effect->magnitude = disposition;
        redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
        goto failed;

    case 'r':
        write_message_line(parley_steal_attempt);
        if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[
                                   QMAJIK_AGILITY_BASE_STAT_INDEX]) *
                PARLEY_RIPOFF_STAT_MULTIPLIER) {
            if (target->inventory == 0)
                goto nothing_to_steal;

            selected_item = target->inventory;
            item_count = 0;
            while (selected_item != 0) {
                ++item_count;
                while ((selected_item->flags & QMAJIK_ITEM_CHAINED) != 0)
                    selected_item = selected_item->next;
                selected_item = selected_item->next;
            }
            if (item_count != 0)
                selection_index = random_below(item_count);

            selected_item = target->inventory;
            while (selected_item != 0) {
                if (item_count == selection_index)
                    break;
                --item_count;
                while ((selected_item->flags & QMAJIK_ITEM_CHAINED) != 0)
                    selected_item = selected_item->next;
                selected_item = selected_item->next;
            }
            unlink_actor_node(target, selected_item);
            selected_item->row = actor->row;
            selected_item->column = actor->column;
            insert_inventory_chain(actor, selected_item);
            write_message_line(parley_stole);
            if (random_below(PARLEY_INFORMATION_ROLL_FACES) >=
                    PARLEY_STEAL_UNNOTICED_AT)
                goto clamp_disposition;
decrement_disposition:
            disposition--;
clamp_disposition:
            disposition = disposition < 0 ? 0 : disposition;
            goto parley_menu;

nothing_to_steal:
            write_message_line(parley_nothing_to_steal);
            if (random_below(PARLEY_INFORMATION_ROLL_FACES) <
                    PARLEY_CAUGHT_ROLL_UNDER) {
                write_message_line(parley_caught);
                disposition = 0;
                if (disposition_effect == 0)
                    goto create_hostile_record;
update_hostile_record:
                disposition_effect->magnitude = disposition;
make_hostile:
                target->quarry = actor;
                actor->stored_moves += pace_after_effects(actor);
                redraw_screen_rows(PARLEY_SCREEN_ROW_COUNT);
succeeded:
                return 1;
            }
            if (random_below(PARLEY_SEEN_ROLL_FACES) <
                    PARLEY_SEEN_ROLL_UNDER) {
                write_message_line(parley_seen);
                goto decrement_disposition_twice;
            }
            goto parley_menu;
        }
        write_message_line(parley_failed);
        goto parley_menu;

    case 'g':
        if (parley_hands(actor) == 0 && actor->inventory == 0) {
            write_message_line(parley_nothing_to_give);
            goto parley_menu;
        }
        selected_item = notify_matching_items(actor, 0, 0);
        if (selected_item == 0) {
            write_message_line(parley_nothing_chosen);
            goto parley_menu;
        }
        if (parley_hands(actor)->right_hand == selected_item &&
            any_effect_handles(parley_hands(actor)->right_hand->effects,
                               QMAJIK_TAG_FASTENED_ITEM, actor) != 0)
            goto parley_menu;
        if (parley_hands(actor)->left_hand == selected_item &&
            any_effect_handles(parley_hands(actor)->left_hand->effects,
                               QMAJIK_TAG_FASTENED_ITEM, actor) != 0)
            goto parley_menu;

        if (parley_hands(actor)->right_hand != selected_item &&
            parley_hands(actor)->left_hand != selected_item) {
            unlink_actor_node(actor, selected_item);
            selected_item->row = actor->row;
            selected_item->column = actor->column;
        }
        if (parley_hands(actor)->right_hand == selected_item) {
            parley_hands(actor)->right_hand = 0;
            if (parley_hands(actor)->left_hand == selected_item)
                parley_hands(actor)->left_hand = 0;
        }
        if (parley_hands(actor)->left_hand == selected_item)
            parley_hands(actor)->left_hand = 0;

        add_object_chain_to_cell(target->row, target->column, selected_item);
        ++disposition;
        disposition = disposition > PARLEY_DISPOSITION_MAXIMUM ?
                      PARLEY_DISPOSITION_MAXIMUM : disposition;
        item_definition = definition_groups[selected_item->item_class] + selected_item->kind;
        item_descriptor = item_definition->variants + selected_item->variant;
        item_value += item_descriptor->base_value;
        if ((current_effect = find_record_by_kind(
                 selected_item->effects,
                 QMAJIK_EFFECT_CURSE_INVERSION)) != 0) {
            remove_actor_record(selected_item, (void far *)1);
decrement_disposition_twice:
            --disposition;
            --disposition;
            goto clamp_disposition;
        }
        current_effect = selected_item->effects;
        while (current_effect != 0) {
            if ((current_effect->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
                item_value += PARLEY_ENCHANTMENT_VALUE;
            current_effect = current_effect->next;
        }
        remove_actor_record(selected_item, (void far *)1);
        gift_result = 0;
        level_difference = (int)target->level - (int)actor->level;
        if (level_difference <= PARLEY_GIFT_LEVEL_LIMIT ||
            item_value -
                (level_difference * PARLEY_GIFT_LEVEL_VALUE +
                 PARLEY_GIFT_BASE_VALUE) > 0)
            gift_result = 1;
        write_message_line(parley_thanks);
        if (gift_result == 0)
            goto parley_menu;
        if (target->leader != 0) {
            write_message_line(parley_master_thanks);
            goto parley_menu;
        }
        if (parley_spell_endowment(target, actor, level_difference) != 0)
            goto failed;
        if ((target->modes & QMAJIK_CREATURE_REJECTS_RECRUITING) != 0)
            goto parley_ungrateful_message;
        write_message_line(parley_help);
        write_message_line(parley_join);
        target->leader = actor;
        target->quarry = 0;
        follower_position_effect = prepend_effect_record(
            target, QMAJIK_EFFECT_FOLLOWER_POSITION, 0, 1,
            QMAJIK_TAG_ACTION_PHASE,
            QMAJIK_HANDLER_FOLLOWER_POSITION);
        current_effect = make_record(
            QMAJIK_EFFECT_FOLLOWER_DURATION, 0,
            PARLEY_FOLLOWER_BASE_MAGNITUDE,
            QMAJIK_TAG_PRE_ACTION_PHASE,
            QMAJIK_HANDLER_FOLLOWER_DURATION);
        insert_node_after(follower_position_effect, current_effect);
        if (level_difference < PARLEY_MUCH_WEAKER_LEVEL_LIMIT)
            gift_result = PARLEY_MUCH_WEAKER_DURATION;
        else if (level_difference < PARLEY_WEAKER_LEVEL_LIMIT)
            gift_result = PARLEY_WEAKER_DURATION;
        else if (level_difference < PARLEY_STRONGER_LEVEL_LIMIT)
            gift_result = PARLEY_PEER_DURATION;
        else if (level_difference < PARLEY_MUCH_STRONGER_LEVEL_LIMIT)
            gift_result = PARLEY_STRONGER_DURATION;
        else
            gift_result = PARLEY_MUCH_STRONGER_DURATION;
        create_event_record(0, target, (void far *)0, follower_position_effect,
                            gift_result, PARLEY_FOLLOWER_EVENT_KIND, 0);
        goto parley_menu;

parley_ungrateful_message:
        write_message_line(parley_ungrateful);
        goto parley_menu;

    case 'w':
        write_message_line(parley_ignored);
        if (random_below(PARLEY_INFORMATION_ROLL_FACES) >=
                PARLEY_WHEEDLE_ROLL_UNDER)
            goto parley_menu;
        write_message_line(parley_warning);
        goto decrement_disposition;

    case 'b':
        if (available_action_count < PARLEY_SHOP_ACTION_COUNT)
            goto parley_menu;
        write_message_line(parley_buy_what);
        selected_item = notify_matching_items(actor, 0, 0);
        if (selected_item == 0)
            goto parley_menu;
        if ((selected_item->flags & QMAJIK_ITEM_SHOP_STOCK) == 0) {
            write_message_line(parley_not_stock);
            goto parley_menu;
        }
        item_definition = definition_groups[selected_item->item_class] + selected_item->kind;
        item_descriptor = item_definition->variants + selected_item->variant;
        item_value = 0;
        if ((selected_item->flags & QMAJIK_ITEM_IDENTIFIED) != 0) {
            if (item_descriptor->base_value != 0) {
                item_value += item_descriptor->base_value * selected_item->level;
                current_effect = selected_item->effects;
                while (current_effect != 0) {
                    if ((current_effect->kind &
                         QMAJIK_MASTER_VARIANT_MARK) != 0)
                        item_value +=
                            (current_effect->magnitude /
                             PARLEY_ENCHANTMENT_PRICE_DIVISOR) * item_value;
                    current_effect = current_effect->next;
                }
            }
        } else {
            item_value += item_descriptor->base_value;
        }

show_buy_price:
        strcpy(message_buffer, parley_costs);
        strcat(message_buffer,
               itoa(item_value, number_buffer, PARLEY_DECIMAL_RADIX));
        strcat(message_buffer, parley_pay);
        write_message_line(message_buffer);
        purchase_answer = read_key_code();
        if (purchase_answer == 'n') {
            input_or_charisma =
                total_actor_effect(actor, QMAJIK_TAG_CHARISMA,
                                   actor->stats->base_stats[
                                       QMAJIK_CHARISMA_BASE_STAT_INDEX]);
            if (input_or_charisma > QMAJIK_AVERAGE_CHARISMA) {
                item_value -=
                    ((input_or_charisma - QMAJIK_AVERAGE_CHARISMA) *
                     item_value) / QMAJIK_CHARISMA_PRICE_DIVISOR;
                strcpy(message_buffer, parley_friend_price);
                strcat(message_buffer,
                       itoa(item_value, number_buffer,
                            PARLEY_DECIMAL_RADIX));
                strcat(message_buffer, parley_pay);
                write_message_line(message_buffer);
                purchase_answer = read_key_code();
            }
        }
        if (purchase_answer != 'y')
            goto parley_menu;
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        if (current_effect != 0) {
            if (current_effect->magnitude - item_value < 0) {
                write_message_line(parley_not_enough_credit);
                goto parley_menu;
            }
            current_effect->magnitude -= item_value;
            selected_item->flags &= PARLEY_CLEAR_SHOP_STOCK_MASK;
            goto parley_menu;
        }
        write_message_line(parley_no_credit_yet);
        goto parley_menu;

    case 's':
        if (available_action_count < PARLEY_SHOP_ACTION_COUNT)
            goto parley_menu;
        write_message_line(parley_sell_what);
        selected_item = notify_matching_items(actor, 0, 0);
        if (selected_item == 0)
            goto parley_menu;
        item_definition = definition_groups[selected_item->item_class] + selected_item->kind;
        item_descriptor = item_definition->variants + selected_item->variant;
        item_value = 0;
        if ((int)actor->level - PARLEY_UNKNOWN_ITEM_LEVEL_MARGIN >
                selected_item->level ||
            (selected_item->flags & QMAJIK_ITEM_IDENTIFIED) != 0) {
            if (item_descriptor->base_value == 0)
                goto show_sell_price;
            item_value += item_descriptor->base_value +
                          selected_item->level * PARLEY_GIFT_LEVEL_VALUE;
            current_effect = find_record_by_kind(
                selected_item->effects, QMAJIK_EFFECT_QUANTITY);
            if (current_effect != 0)
                item_value *= current_effect->magnitude;
            current_effect = selected_item->effects;
            while (current_effect != 0) {
                if ((current_effect->kind &
                     QMAJIK_MASTER_VARIANT_MARK) != 0) {
                    item_value *= PARLEY_SELL_PRICE_DIVISOR;
                    goto show_sell_price;
                }
                current_effect = current_effect->next;
            }
        } else {
            item_value += item_descriptor->base_value;
            current_effect = find_record_by_kind(
                selected_item->effects, QMAJIK_EFFECT_QUANTITY);
            if (current_effect != 0)
                item_value *= current_effect->magnitude;
        }

show_sell_price:
        strcpy(message_buffer, parley_will_pay);
        strcat(message_buffer,
               itoa(item_value / PARLEY_SELL_PRICE_DIVISOR + 1,
                    number_buffer, PARLEY_DECIMAL_RADIX));
        strcat(message_buffer, parley_sell_prompt);
        write_message_line(message_buffer);
        purchase_answer = read_key_code();
        if (purchase_answer != 'y')
            goto parley_menu;
        if ((selected_item->flags & QMAJIK_ITEM_SHOP_STOCK) != 0) {
            write_message_line(parley_own_stock);
            goto decrement_disposition;
        }
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        if (current_effect == 0)
            current_effect = prepend_effect_record(
                target, QMAJIK_EFFECT_SHOP_CREDIT, 0, 0, 0, 0);
        current_effect->magnitude +=
            item_value / PARLEY_SELL_PRICE_DIVISOR + 1;
        if (parley_hands(actor)->right_hand == selected_item)
            parley_hands(actor)->right_hand = 0;
        else if (parley_hands(actor)->left_hand == selected_item)
            parley_hands(actor)->left_hand = 0;
        else
            unlink_actor_node(actor, selected_item);
        selected_item->flags |= QMAJIK_ITEM_SHOP_STOCK;
        place_on_map(actor->row, actor->column, selected_item);
        write_message_line(parley_business);
        goto parley_menu;

    case 'c':
        if (available_action_count < PARLEY_SHOP_ACTION_COUNT)
            goto parley_menu;
        current_effect = find_record_by_kind(target->effects,
                                             QMAJIK_EFFECT_SHOP_CREDIT);
        while (current_effect != 0) {
            if (current_effect->handler == QMAJIK_HANDLER_NONE)
                break;
            current_effect = current_effect->next;
            current_effect = find_record_by_kind(
                current_effect, QMAJIK_EFFECT_SHOP_CREDIT);
        }
        if (current_effect != 0) {
            strcpy(message_buffer, parley_credit_prefix);
            strcat(message_buffer,
                   itoa(current_effect->magnitude, number_buffer,
                        PARLEY_DECIMAL_RADIX));
            strcat(message_buffer, parley_credit_suffix);
            write_message_line(message_buffer);
        } else {
            write_message_line(parley_no_credit);
        }
        goto parley_menu;

    default:
        write_message_line(parley_option_error);
        goto parley_menu;
    }

failed:
    return 0;
}

/* A gift to a townsfolk spell-caster of at least the student's level
   may teach a spell.  Both professions (the variant byte) must sit in
   the same list, divine or arcane; the candidates are the listed
   spells below level/3+1 of the teacher, one picked at random.  The
   student must carry the spellbook and the page matching the spell's
   level, and must not already know it (kind = spell | 0x8000 on the
   page).  On success the spell record is added to the page with the
   master-table strength and handler words, and the teacher announces
   the gift and disappears. */
int parley_spell_endowment(qmajik_actor far *teacher,
                           qmajik_actor far *student,
                           int level_difference)
{
    int far *eligible_spells;
    int far *spell_limit;
    qmajik_item far *book_or_page;
    register int count_or_level;
    register int chosen_index;

    if (level_difference < 0 ||
        teacher->kind_index != PARLEY_TOWNSFOLK_KIND)
        return 0;

    eligible_spells = 0;
    if ((teacher->variant == PARLEY_DIVINE_CLASS_6 ||
         teacher->variant == PARLEY_DIVINE_CLASS_12 ||
         teacher->variant == PARLEY_DIVINE_CLASS_14 ||
         teacher->variant == PARLEY_DIVINE_CLASS_15 ||
         teacher->variant == PARLEY_SHARED_CLASS_20 ||
         teacher->variant == PARLEY_DIVINE_CLASS_22 ||
         teacher->variant == PARLEY_DIVINE_CLASS_23) &&
        (student->variant == PARLEY_DIVINE_CLASS_6 ||
         student->variant == PARLEY_DIVINE_CLASS_12 ||
         student->variant == PARLEY_DIVINE_CLASS_14 ||
         student->variant == PARLEY_DIVINE_CLASS_15 ||
         student->variant == PARLEY_SHARED_CLASS_20 ||
         student->variant == PARLEY_DIVINE_CLASS_22 ||
         student->variant == PARLEY_DIVINE_CLASS_23))
        eligible_spells = divine_spells;

    if (eligible_spells == 0 &&
        (teacher->variant == PARLEY_ARCANE_CLASS_2 ||
         teacher->variant == PARLEY_ARCANE_CLASS_3 ||
         teacher->variant == PARLEY_ARCANE_CLASS_7 ||
         teacher->variant == PARLEY_ARCANE_CLASS_8 ||
         teacher->variant == PARLEY_ARCANE_CLASS_9 ||
         teacher->variant == PARLEY_SHARED_CLASS_20 ||
         teacher->variant == PARLEY_ARCANE_CLASS_21) &&
        (student->variant == PARLEY_ARCANE_CLASS_2 ||
         student->variant == PARLEY_ARCANE_CLASS_3 ||
         student->variant == PARLEY_ARCANE_CLASS_7 ||
         student->variant == PARLEY_ARCANE_CLASS_8 ||
         student->variant == PARLEY_ARCANE_CLASS_9 ||
         student->variant == PARLEY_SHARED_CLASS_20 ||
         student->variant == PARLEY_ARCANE_CLASS_21))
        eligible_spells = arcane_spells;

    if (eligible_spells == 0)
        return 0;

    spell_limit = eligible_spells;
    count_or_level = 0;
    while (spell_definitions[*spell_limit].level <
               teacher->level / PARLEY_TEACHER_LEVEL_DIVISOR + 1 &&
           *spell_limit != QMAJIK_MASTER_VARIANT_LIST_END) {
        ++count_or_level;
        ++spell_limit;
    }
    if (count_or_level == 0)
        return 0;

    chosen_index = random_below(count_or_level);
    --chosen_index;
    count_or_level = 0;
    while (count_or_level++ < chosen_index)
        ++eligible_spells;

    book_or_page = student->inventory;
    if (book_or_page != 0)
        goto find_book;
    goto missing_book;
find_book:
    while (book_or_page != 0 &&
           definition_groups[book_or_page->item_class] + book_or_page->kind !=
               &spellbook_definition &&
           book_or_page->variant != QMAJIK_SPELLBOOK_ANCHOR_VARIANT)
        book_or_page = book_or_page->next;
    if (book_or_page == 0) {
missing_book:
        write_message_line(no_spellbook);
        return 0;
    }

    while (book_or_page != 0 &&
           definition_groups[book_or_page->item_class] + book_or_page->kind !=
               &spellbook_page_definition &&
           book_or_page->variant != QMAJIK_SPELLBOOK_FOLLOWER_VARIANT)
        book_or_page = book_or_page->next;

    count_or_level = PARLEY_FIRST_SPELL_LEVEL;
    while (book_or_page != 0 &&
           spell_definitions[*eligible_spells].level != count_or_level &&
           count_or_level < PARLEY_SPELL_LEVEL_END) {
        ++count_or_level;
        book_or_page = book_or_page->next;
    }
    if (book_or_page == 0 ||
        count_or_level > PARLEY_MAXIMUM_SPELL_LEVEL) {
        write_message_line(no_page);
        return 0;
    }

    if (find_record_by_kind(
            book_or_page->effects,
            *eligible_spells | QMAJIK_MASTER_VARIANT_MARK) != 0) {
        write_message_line(already_has_spell);
        return 0;
    }

    write_message_line(endowed_spell);
    strcpy(message_buffer, give_spell_prefix);
    strcat(message_buffer, spell_definitions[*eligible_spells].name);
    write_message_line(message_buffer);
    attach_item_effect(
        book_or_page, *eligible_spells | QMAJIK_MASTER_VARIANT_MARK,
        spell_definitions[*eligible_spells].strength,
        spell_definitions[*eligible_spells].level, QMAJIK_TAG_TAUGHT_SPELL,
        spell_definitions[*eligible_spells].handler);
    play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
    write_message_line(trainer_disappears);
    remove_parley_actor(teacher);
    return 1;
}

#undef parley_hands

#undef message_buffer
#undef display_constants
#undef parley_field_lists
#undef parley_actor_lists
#undef parley_map
#undef spell_definitions
#undef definition_groups
#undef spellbook_page_definition
#undef spellbook_definition
/* ===== End inlined source: talkcmd.c ===== */
/* ===== Begin inlined source: navdata.c ===== */
#include "navdata.h"

/*
 * Navigation, spell-list, and parley text data for segment C28440, in the
 * executable's exact emission order.  parley_with_monster's automatic-array
 * templates precede this block; every string is forward-declared by
 * the routines above that use it.
 */

int divine_spells[] = {
    3, 4, 2, 6, 7, 8, 9, 10, 11, 14, 20, 25, 26, 30, 31,
    32, 34, 35, 29, 36, 37, 39, 40, 41, 45, 43, 44, 49, 50,
    51, 52, 53, 58, 59, 66, 67, 68, 70, 72, 74, 76, 78, 86,
    83, 84, 88, 255
};

int arcane_spells[] = {
    0, 1, 2, 3, 4, 5, 21, 22, 23, 24, 25, 26, 27, 28, 30,
    31, 32, 33, 38, 39, 40, 41, 45, 46, 54, 55, 56, 57, 60,
    64, 65, 66, 69, 70, 72, 76, 77, 78, 79, 80, 81, 82, 85,
    86, 87, 88, 255
};

char less_tired_message[] = "you are less tired";

char jump_prefix[] = "the ";
char jump_towards_player[] = " jumps towards you";
char jump_suffix[] = " jumps";

char tracking_created_message[] = "Welcome to my Shoppe!";
char tracking_subject_prefix[] = "Hey! ";
char tracking_subject_suffix[] = ", you have not paid yet!";
char tracking_visible_message[] = "one more step and I call the guards!!";
char tracking_lost_message[] = "You thief!! Guards! Guards!!";

char parley_mood_prepared[] = "prepared to attack";
char parley_mood_angry[] = "angry";
char parley_mood_peeved[] = "peeved";
char parley_mood_unhappy[] = "unhappy";
char parley_mood_irritated[] = "irritated";
char parley_mood_noncommittal[] = "noncommittal";
char parley_mood_more_pleased[] = "more pleased";
char parley_mood_optimistic[] = "optimistic";
char parley_mood_friendlier[] = "friendlier";
char parley_mood_cooperative[] = "cooperative";
char parley_mood_beneficiant[] = "beneficiant";

char parley_option_attack[] = "a - sneak attack";
char parley_option_give[] = "g - give item or coins";
char parley_option_wheedle[] = "w - wheedle spare change";
char parley_option_ripoff[] = "r - attempt to ripoff";
char parley_option_information[] = "i - ask for information";
char parley_option_buy[] = "b - buy";
char parley_option_sell[] = "s - sell";
char parley_option_credit[] = "c - credit check";

char parley_select[] = "select monster to parley";
char parley_no_monster[] = "no monster here";
char parley_self[] = "you cannot parley yourself!";
char parley_too_far[] = "monster too far away to parley";
char parley_refused[] =
    "the monster sneers at you and attacks!";
char parley_silence[] = "he does not seem to hear you!";
char parley_angry[] = "this is an angry monster!";
char parley_too_dumb[] = "monster too dumb to parley";
char parley_success[] = "monster will parley!";
char parley_title[] = "PARLEY MONSTER";
char parley_shopkeeper[] = "ain't I cute?";
char parley_mood_prefix[] = "Monster is ";
char parley_breaks_off[] =
    ". The monster breaks off parley";
char parley_attacks[] = " and attacks";
char parley_continue[] = "hit any key to continue!";
char parley_prompt[] = ". Select action or <esc> parley";
char parley_change[] = "here's your change!";
char parley_information_refused[] =
    "it snarls, hummph..I've told you too much";
char parley_attack_failed[] =
    "the attack fails! The monster is angry!";
char parley_free_attack[] = "you get a free attack";
char parley_steal_attempt[] = "you attempt to steal";
char parley_stole[] = "you steal something!";
char parley_nothing_to_steal[] =
    "monster has nothing to steal";
char parley_caught[] = "but it caught you in the attempt";
char parley_seen[] = "it may have seen you try it";
char parley_failed[] = "you fail";
char parley_nothing_to_give[] = "nothing to give";
char parley_nothing_chosen[] = "nothing chosen to give";
char parley_thanks[] = "he mutters thanks...";
char parley_master_thanks[] =
    "the monster and his master mutter thanks";
char parley_help[] = "the monster says he will help you";
char parley_join[] = "by joining your party for a while";
char parley_ungrateful[] =
    "(pssst...he does not seem too terribly grateful)";
char parley_ignored[] = "the monster ignores you";
char parley_warning[] = "he tells you to stop bugging him";
char parley_buy_what[] = "buy what?";
char parley_not_stock[] =
    "that item is not in my inventory";
char parley_costs[] = "that costs ";
char parley_pay[] = ". Pay? (y/n)";
char parley_friend_price[] =
    "Ok Buddy, since you're my friend only ";
char parley_not_enough_credit[] =
    "you do not have enough credit for this";
char parley_no_credit_yet[] =
    "you have no credit with me yet!";
char parley_sell_what[] = "sell what?";
char parley_will_pay[] = "I will pay ";
char parley_sell_prompt[] = ". Sell? (y/n)";
char parley_own_stock[] = "I do not buy my own stock!";
char parley_business[] =
    "thanks for your business, fine adventurer!";
char parley_credit_prefix[] = "you have ";
char parley_credit_suffix[] =
    " gold pieces line of credit";
char parley_no_credit[] =
    "you have no credit with me, you bum!";
char parley_option_error[] =
    "you must enter the option letter!";

char no_spellbook[] = "you have no spellbook, too bad!";
char no_page[] = "cannot find page";
char already_has_spell[] = "Sorry, you already have this spell";
char endowed_spell[] =
    "he states, I endow you with a new spell!";
char give_spell_prefix[] = "I give you ";
char trainer_disappears[] = "he disappears";
/* ===== End inlined source: navdata.c ===== */
/* ===== Begin inlined source: wound.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "msgbuf.h"
/* Escalating pool-immersion wound handling recovered from MAJIK.EXE. */

/* Contextual name for the canonical pool-depth effect. */
typedef qmajik_effect_record wound_source;

enum pool_immersion_rule {
    POOL_DEPTH_TIER_DIVISOR = 3,
    POOL_WET_FEET_TIER = 0,
    POOL_WET_KNEES_TIER = 1,
    POOL_WADING_TIER = 2,
    POOL_WADING_PACE_DIVISOR = 2,
    POOL_WADING_PACE_BASE = 1,
    POOL_SLIP_ROLL_FACES = 100,
    POOL_SLIP_DEXTERITY_SCALE = 2,
    POOL_IMMERSION_DAMAGE_BASE = 1
};

/* +0x143 is the hero pointer (0x4_06B3, catalog section 11). */
#define current_actor \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define wound_message_buffer ((char far *)shared_message_buffer)

#define wound_subject_prefix ((char near *)293)
char wound_start_message[] = "you are in a pool!";
char wound_zero_message[] = "your feet get wet";
char wound_one_message[] = "your knees get wet";
char wound_two_message[] = "you wade through the pool";
char wound_two_player_message[] = "your feet slip out from under you!";
char wound_two_observer_message[] = " slips from sight in the pool";
char wound_large_player_message[] = "you are completely immersed, you try to breathe!";
char wound_large_observer_message[] = " is completely immersed";
char wound_death_player_message[] = "you drown!";
char wound_death_observer_message[] = " drowns!";
char wound_blocked_player_message[] = "fortunately you can breathe liquids!";

/* Standing in a pool: the depth in thirds picks the tier - wet feet,
   wet knees, wading (with a slip roll against stats_base[1], tag
   0x41e, that costs extra time), or full immersion.  Immersion drains
   hit points unless a kind-0x5d effect lets the actor breathe liquids,
   and going below zero drowns it.  Observer messages are shown when
   the hero has a straight path to the victim. */
int apply_pool_immersion(qmajik_actor far *actor,
                           wound_source far *source)
{
    if (current_actor == actor) {
        write_message_line(wound_start_message);
        play_sound_effect(QMAJIK_SOUND_HISS_TIMED);
    }

    switch (source->magnitude / POOL_DEPTH_TIER_DIVISOR) {
    case POOL_WET_FEET_TIER:
        if (current_actor == actor)
            write_message_line(wound_zero_message);
        break;

    case POOL_WET_KNEES_TIER:
        if (current_actor == actor)
            write_message_line(wound_one_message);
        break;

    case POOL_WADING_TIER:
        if (current_actor == actor)
            write_message_line(wound_two_message);

        actor->stored_moves +=
            pace_after_effects(actor) / POOL_WADING_PACE_DIVISOR +
            POOL_WADING_PACE_BASE;
        if (random_below(POOL_SLIP_ROLL_FACES) >
            total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                               actor->stats->base_stats[
                                   QMAJIK_AGILITY_BASE_STAT_INDEX]) *
                POOL_SLIP_DEXTERITY_SCALE) {
            if (current_actor == actor) {
                write_message_line(wound_two_player_message);
            } else if (can_see_coordinate(current_actor, actor->row,
                                               actor->column) != 0) {
                strcpy(wound_message_buffer,
                       (char far *)wound_subject_prefix);
                strcat(wound_message_buffer,
                       describe_related_owner(actor));
                strcat(wound_message_buffer,
                       wound_two_observer_message);
                write_message_line(wound_message_buffer);
            }
        }
        break;

    default:
        if (current_actor == actor) {
            write_message_line(wound_large_player_message);
        } else if (can_see_coordinate(current_actor, actor->row,
                                           actor->column) != 0) {
            strcpy(wound_message_buffer,
                   (char far *)wound_subject_prefix);
            strcat(wound_message_buffer, describe_related_owner(actor));
            strcat(wound_message_buffer, wound_large_observer_message);
            write_message_line(wound_message_buffer);
        }

        actor->stored_moves += pace_after_effects(actor);
        if (find_record_by_kind(
                actor->effects, QMAJIK_EFFECT_WATER_BREATHING) == 0) {
            actor->stats->hit_points -=
                source->magnitude / POOL_DEPTH_TIER_DIVISOR +
                POOL_IMMERSION_DAMAGE_BASE;
            if (actor->stats->hit_points < 0) {
                if (current_actor == actor) {
                    write_message_line(wound_death_player_message);
                } else if (can_see_coordinate(current_actor, actor->row,
                                                   actor->column) != 0) {
                    strcpy(wound_message_buffer,
                           (char far *)wound_subject_prefix);
                    strcat(wound_message_buffer,
                           describe_related_owner(actor));
                    strcat(wound_message_buffer,
                           wound_death_observer_message);
                    write_message_line(wound_message_buffer);
                }
                destroy_actor(actor);
                return 1;
            }
        } else if (current_actor == actor) {
            write_message_line(wound_blocked_player_message);
        }
        break;
    }
    return 0;
}

#undef wound_message_buffer
#undef current_actor
/* ===== End inlined source: wound.c ===== */
/* ===== Begin inlined source: steal.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Actor theft resolution recovered from MAJIK.EXE. */

/* This call ABI carries the shared DGROUP buffer as a near offset. */
extern char far shared_message_buffer[];
#define theft_message_buffer shared_message_buffer

#define theft_actor_prefix ((char near *)293)
char theft_tug_message[] = "you feel a tug on your pack!";
char theft_attempt_message[] = "you attempt to steal!";
char theft_success_prefix[] = "you steal a";
char theft_disappears_suffix[] = " disappears!!!";

/* Resolve the acting thief's pickpocket attempt on the victim.  A roll
   against the victim's perception (tag 0x41e) lets the victim feel the
   tug (or announces the hero's own attempt).  A successful attack roll
   moves the head of the victim's inventory into the thief's pack; a
   monster thief then vanishes - detached from its square and replaced
   elsewhere - with a message when the robbed hero can still reach it.
   The thief pays a full action either way. */
int resolve_actor_theft(qmajik_actor far *victim)
{
    void far *item;

    if (random_below(100) <
        total_actor_effect(victim, QMAJIK_TAG_DEXTERITY,
                           victim->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX])) {
        if (shared_game_state.hero == victim)
            write_message_line(theft_tug_message);
        else if (shared_game_state.focus_actor == shared_game_state.hero)
            write_message_line(theft_attempt_message);
    }

    if (resolve_actor_attack(shared_game_state.focus_actor, victim) != 0) {
        if ((item = victim->inventory) != 0) {
            unlink_actor_node(victim, item);
            insert_inventory_chain(shared_game_state.focus_actor, item);

            if (shared_game_state.focus_actor == shared_game_state.hero) {
                strcpy(theft_message_buffer, theft_success_prefix);
                strcat(theft_message_buffer,
                       format_item_display_name(item));
                write_message_line(theft_message_buffer);
            }

            if (can_see_coordinate(victim,
                                        shared_game_state.focus_actor->row,
                                        shared_game_state.focus_actor->column) != 0 &&
                shared_game_state.hero == victim) {
                play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
                strcpy(theft_message_buffer,
                       (char far *)theft_actor_prefix);
                strcat(theft_message_buffer,
                       describe_related_owner(shared_game_state.focus_actor));
                strcat(theft_message_buffer,
                       theft_disappears_suffix);
                write_message_line(theft_message_buffer);
            }

            if (shared_game_state.focus_actor != shared_game_state.hero) {
                detach_actor_from_cell(shared_game_state.focus_actor);
                place_cell_payload(0, 0, shared_game_state.focus_actor);
            }
        }
    }

    shared_game_state.focus_actor->stored_moves +=
        pace_after_effects(shared_game_state.focus_actor);
    return 1;
}

#undef theft_message_buffer
/* ===== End inlined source: steal.c ===== */
/* ===== Begin inlined source: follow.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "msgbuf.h"
/* Noise-driven waking and retargeting recovered from MAJIK.EXE. */

/* +8 is the record/field list table at 0x4_0AD2 (catalog section 9). */
#define follow_field_groups \
    (*(unsigned long far * far *)(&floor_list_table + 8U))
#define follow_message_buffer ((char far *)shared_message_buffer)
#define follow_map ((qmajik_index_row far *)shared_game_state.grid)

static char active_follow_prefix[] = "you hear a ";
static char active_follow_suffix[] = " bellow!";
#define actor_follow_prefix ((char near *)293)
static char actor_follow_suffix[] = " wakes up!!";

/* The acting creature's noise reaches this actor.  Only masterless
   acting creatures carry, 9 times in 20, and a silencing-field
   field on the actor's square silences it.  The hero hears a bellow
   when he is the one it happens to; a sleeping actor (state bit 2)
   wakes, with "wakes up!!" if the hero can see it.  An awake actor
   that notices things (mode bit 1 clear) and is not already involved
   picks up the acting creature's quarry - or fixes on the hero when
   the hero made the noise.  The acting creature banks a third of its
   action cost for the disturbance. */
int wake_on_noise(qmajik_actor far *actor)
{
    if (shared_game_state.focus_actor->leader != 0 ||
        random_below(20) < 11)
        return 0;

    if (find_record_by_kind(
            follow_field_groups[follow_map[actor->row]
                [actor->column].record_list],
                QMAJIK_EFFECT_SILENCING_FIELD) != 0)
        return 0;

    if (shared_game_state.hero == actor &&
        shared_game_state.focus_actor != shared_game_state.hero) {
        play_sound_effect(QMAJIK_SOUND_SWEEPS_THREE);
        strcpy(follow_message_buffer, active_follow_prefix);
        strcat(follow_message_buffer,
               describe_related_owner(shared_game_state.focus_actor));
        strcat(follow_message_buffer, active_follow_suffix);
        write_message_line(follow_message_buffer);
    }

    if ((actor->state_flags & 2) != 0) {
        set_record_state(actor, 1);
        if (find_visible_actor(shared_game_state.hero->row,
                               shared_game_state.hero->column,
                               actor->row, actor->column) != 0) {
            sprintf(follow_message_buffer,
                    (char far *)actor_follow_prefix);
            strcat(follow_message_buffer,
                   describe_related_owner(actor));
            strcat(follow_message_buffer, actor_follow_suffix);
            write_message_line(follow_message_buffer);
        }
        if (shared_game_state.focus_actor == shared_game_state.hero)
            return 1;
    }

    if ((actor->modes & 1) == 0 &&
        shared_game_state.hero != actor &&
        actor->leader != shared_game_state.hero &&
        shared_game_state.focus_actor->quarry != actor) {
        if (shared_game_state.focus_actor != shared_game_state.hero)
            actor->quarry = shared_game_state.focus_actor->quarry;
        else {
            actor->quarry = shared_game_state.hero;
            return 1;
        }
    }

    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor) / 3 + 1;
    return 1;
}

#undef follow_message_buffer
#undef follow_field_groups
#undef follow_map
/* ===== End inlined source: follow.c ===== */
/* ===== Begin inlined source: actslave.c ===== */
#include "qapi.h"
#include "actors.h"
#include "menus.h"
#include "itemfar.h"
#include "msgbuf.h"
/* Monster wear and take-off actions recovered from MAJIK.EXE. */

/* Item variant descriptor, 33 bytes (catalog section 7). */
/* Item kind entry, 11 bytes (catalog section 7). */
/* Per-class kind-table pointers (item_definition_data+16765; the class-tables region
   the catalog places at 0x4_4C67, section 7). */
#define definition_groups \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define message_buffer ((char far *)shared_message_buffer)
extern int far menu_list_count;
extern unsigned char far menu_display_data;
/* How many entries the last inventory menu drew (menu_display_data+0xEC4). */
#define menu_list_count QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)


int wear_selected_item(qmajik_actor far *actor,
                       qmajik_item far *selected);
int detach_selected_item(qmajik_actor far *actor,
                         qmajik_item far *selected);
int takeoff_selected_item(qmajik_actor far *actor,
                          qmajik_item far *selected);

static char monster_cannot_wear[] =
    "the monster is unable to wear things";
static char monster_flying_wear[] =
    "the monster is flying and cannot wear things";
static char nothing_chosen[] = "nothing chosen";
static char monster_flying_takeoff[] =
    "the monster is flying and cannot takeoff things";
static char nothing_worn[] = "not wearing anything";
static char takeoff_prompt[] = "Take off what?";
static char nothing_to_fast[] = "there is nothing to fasten it to!";
static char no_place_to_put[] = "no place to put it";
/* The "the " string inside the game-state block (DGROUP offset 293). */
#define article ((char near *)293)
static char puts_the[] = " puts the";
static char in_pack[] = "in it's pack";
static char puts_on[] = " puts on the";
static char takes_off[] = " takes off the";

/* Monster 'wear' command: refused without an equipment block or while
   flying (mode 0x10); otherwise the chosen item goes to
   wear_selected_item. */
int action_w_for_actor(qmajik_actor far *actor)
{
    qmajik_item far *selected;

    if (actor->equipment_slots == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(monster_flying_wear);
        return 0;
    }
    clear_screen_entries();
    selected = notify_matching_items(
        actor, QMAJIK_ITEM_LOCATION_MASK, QMAJIK_CATEGORY_WEARABLE);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return wear_selected_item(actor, selected);
}

/* Monster 'take off' command: same guards, then the worn-item menu
   picks what takeoff_selected_item removes. */
int action_t_for_actor(qmajik_actor far *actor)
{
    qmajik_item far *selected;

    if (actor->equipment_slots == 0) {
        write_message_line(monster_cannot_wear);
        return 0;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(monster_flying_takeoff);
        return 0;
    }
    clear_screen_entries();
    draw_actor_inventory(actor, QMAJIK_ITEM_LOCATION_MASK);
    if (menu_list_count == 0) {
        write_message_line(nothing_worn);
        return 0;
    }
    selected = select_menu_list_record(takeoff_prompt, 1);
    if (selected == 0) {
        write_message_line(nothing_chosen);
        return 0;
    }
    return takeoff_selected_item(actor, selected);
}

/* Put the item on.  Fastenable items (descriptor flag 0x4000) chain
   onto the end of a chosen hand slot's item (item flag bit 1 links the
   chain); ordinary items take a free slot, and one whose category bit
   0x100 claims slot 1 first sends the current occupant back to the
   pack.  Kind 0x3eb lets a held item veto its removal; kind 0x3e9
   fires the worn item's on-wear effects. */
int wear_selected_item(qmajik_actor far *actor,
                       qmajik_item far *selected)
{
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int index;

    equipment_cursor = actor->equipment_slots;
    definition = &definition_groups[selected->item_class][selected->kind];
    descriptor = &definition->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0)
        goto regular_item;

    if ((index = select_pin_anchor_slot(actor)) < 0) {
        write_message_line(nothing_to_fast);
        goto failed;
    }
    equipment_cursor += index;
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;
    chain_cursor = *equipment_cursor;
    while (chain_cursor->next != 0 &&
           (chain_cursor->flags | 1) != 0)  /* (sic: |, always true) */
        chain_cursor = chain_cursor->next;
    chain_cursor->next = selected;
    selected->previous = chain_cursor;
    chain_cursor->flags |= 1;
    goto equipped;

regular_item:
    if ((index = find_free_equipment_slot(actor, selected)) < 0) {
        write_message_line(no_place_to_put);
        goto failed;
    }
    goto regular_item_selected;

failed:
    return 0;

regular_item_selected:
    if (detach_selected_item(actor, selected) != 0)
        goto succeeded;

    if ((descriptor->categories & QMAJIK_CATEGORY_SHIELD_ARM) != 0) {
        if (actor->equipment_slots[1] != 0) {
            if (run_tag_items(
                    actor->equipment_slots[1], QMAJIK_TAG_FASTENED_ITEM) != 0)
                goto finished;
            insert_inventory_chain(actor, actor->equipment_slots[1]);
            strcpy(message_buffer, (char far *)article);
            strcat(message_buffer, describe_related_owner(actor));
            strcat(message_buffer, puts_the);
            strcat(message_buffer,
                   format_item_display_name(
                       actor->equipment_slots[1]));
            strcat(message_buffer, in_pack);
            write_message_line(message_buffer);
            if (actor->equipment_slots[1] ==
                actor->equipment_slots[0])
                actor->equipment_slots[0] = 0;
        }
        actor->equipment_slots[1] = selected;
    }
    equipment_cursor += index;
    *equipment_cursor = selected;

equipped:
    strcpy(message_buffer, (char far *)article);
    strcat(message_buffer, describe_related_owner(actor));
    strcat(message_buffer, puts_on);
    strcat(message_buffer, format_item_display_name(selected));
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(message_buffer);
    walk_mutating_effects(selected, QMAJIK_TAG_ON_WEAR);

finished:
    actor->stored_moves += pace_after_effects(actor);
succeeded:
    return 1;
}

/* Free the item from wherever it is held.  Pack items just unlink; an
   item in hand slot 0 or 1 may veto (kind 0x3eb) - a veto still costs
   the turn.  Returns non-zero when the caller must stop. */
int detach_selected_item(qmajik_actor far *actor,
                         qmajik_item far *selected)
{
    if (actor->equipment_slots[0] != selected &&
        actor->equipment_slots[1] != selected) {
        unlink_actor_node(actor, selected);
        goto zero_return;
    }
    if (actor->equipment_slots[0] == selected) {
        if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) != 0)
            goto finished;
        actor->equipment_slots[0] = 0;
    }
    if (actor->equipment_slots[1] != selected)
        goto zero_return;
    if (run_tag_items(selected, QMAJIK_TAG_FASTENED_ITEM) == 0)
        goto clear_secondary;

finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;

clear_secondary:
    actor->equipment_slots[1] = 0;
zero_return:
    return 0;
}

/* Take the item off.  Ordinary items stamp their fastened chain with
   the actor's square and may be vetoed by kind 0x3ea (on-take-off);
   fastened items (descriptor flag 0x4000) instead unlink from their
   chain, clearing the link bits.  Either way the item returns to the
   pack with a message. */
int takeoff_selected_item(qmajik_actor far *actor,
                          qmajik_item far *selected)
{
    qmajik_item far * far *equipment_cursor;
    qmajik_item far *chain_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int index;

    definition = &definition_groups[selected->item_class][selected->kind];
    descriptor = &definition->variants[selected->variant];
    chain_cursor = selected;
    chain_cursor->row = actor->row;
    chain_cursor->column = actor->column;
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) == 0) {
        while (chain_cursor != 0) {
            chain_cursor->row = actor->row;
            chain_cursor->column = actor->column;
            if ((chain_cursor->flags & 1) != 0)
                chain_cursor = chain_cursor->next;
            else
                chain_cursor = 0;
        }
        if (run_tag_items(selected, QMAJIK_TAG_ON_TAKE_OFF) != 0)
            goto finished;
    }

    equipment_cursor = actor->equipment_slots;
    definition = &definition_groups[selected->item_class][selected->kind];
    descriptor = &definition->variants[selected->variant];
    if ((descriptor->flags & QMAJIK_DESCRIPTOR_FASTENS_TO_ITEM) != 0) {
        if (any_effect_handles(selected->effects, QMAJIK_TAG_ON_TAKE_OFF,
                               selected) != 0)
            goto finished;
        if ((selected->flags & 1) == 0)
            selected->previous->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->flags &= QMAJIK_CLEAR_WORD_BIT_0_MASK;
        selected->previous->next = selected->next;
        if (selected->next != 0)
            selected->next->previous = selected->previous;
        selected->next = 0;
        selected->previous = 0;
    } else {
        for (index = 0; index < 16; ++index) {
            if (*equipment_cursor == selected)
                *equipment_cursor = 0;
            ++equipment_cursor;
        }
    }

    insert_inventory_chain(actor, selected);
    strcpy(message_buffer, (char far *)article);
    strcat(message_buffer, describe_related_owner(actor));
    strcat(message_buffer, takes_off);
    strcat(message_buffer, format_item_display_name(selected));
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(message_buffer);

finished:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef menu_list_count
#undef message_buffer
#undef definition_groups
/* ===== End inlined source: actslave.c ===== */
/* ===== Begin inlined source: targdraw.c ===== */
#include "qapi.h"
#include "actors.h"
/* Visible-quarry map blink wrapper recovered from MAJIK.EXE. */

typedef qmajik_actor target_blink_context;


/* Blink the square of the creature's quarry on the map, unless the
   quarry is gone (state 0x80) or nothing has been fixed on. */
int blink_visible_target(target_blink_context far *context)
{
    if (context->quarry != 0 && (context->quarry->state_flags & QMAJIK_CREATURE_GONE) == 0)
        blink_map_position(context->quarry->glyph,
                           context->quarry->row,
                           context->quarry->column);
    return 0;
}
/* ===== End inlined source: targdraw.c ===== */
/* ===== Begin inlined source: flight.c ===== */
#include "qapi.h"
#include "gstate.h"
/* Flying-status transitions recovered from MAJIK.EXE. */

enum flying_transition_rule {
    QMAJIK_FLYING_CHECK_FACES = 20,
    QMAJIK_FLYING_REMAINS_UNDER = 16
};

static char takeoff_message[] = "it takes off flying!";
static char landing_message[] = "it lands!";

/* Set the flying mode bit (0x10) unless already up; announced when the
   hero can see the acting creature.  Costs one banked move. */
int start_flying(qmajik_actor far *actor)
{
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0)
        return 0;
    actor->modes |= QMAJIK_CREATURE_FLYING;
    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column) != 0)
        write_message_line(takeoff_message);
    ++actor->stored_moves;
    return 1;
}

/* A flyer lands 4 times in 20 per tick, announced the same way. */
int possibly_land(qmajik_actor far *actor)
{
    if ((actor->modes & QMAJIK_CREATURE_FLYING) == 0 ||
        random_below(QMAJIK_FLYING_CHECK_FACES) <
            QMAJIK_FLYING_REMAINS_UNDER)
        return 0;
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_4_MASK;
    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column) != 0)
        write_message_line(landing_message);
    ++actor->stored_moves;
    return 1;
}
/* ===== End inlined source: flight.c ===== */
