#include "qapi.h"
#include "gstate.h"
/* Random level population recovered from MAJIK.EXE. */

enum population_rule {
    POPULATION_LEVEL_MULTIPLIER = 2,
    POPULATION_BASE_ACTORS = 8,
    POPULATION_NORMAL_LIMIT = 30,
    POPULATION_REDUCED_LIMIT = 20,
    POPULATION_KIND_ROLL_FACES = 22,
    POPULATION_KIND_ROLL_BASE = 1,
    POPULATION_EXCLUDED_KIND_ONE = 1,
    POPULATION_EXCLUDED_KIND_TWO = 17,
    POPULATION_LEVEL_DIVISOR = 3,
    POPULATION_LEVEL_BASE = 1,
    POPULATION_STATE_ROLL_FACES = 20,
    POPULATION_HUNTING_ROLL_UNDER = 11,
    POPULATION_BAND_DEPTH_START = 30,
    POPULATION_BAND_DEPTH_DIVISOR = 2,
    POPULATION_MAXIMUM_BAND_SIZE = 10,
    POPULATION_BAND_DECAY_ROLL_FACES = 10,
    POPULATION_BAND_DECAY_ROLL_UNDER = 5,
    POPULATION_BAND_DECAY_DIVISOR = 4,
    POPULATION_BAND_LEVEL_BASE = 1,
    POPULATION_FOLLOWER_ROLL_FACES = 20,
    POPULATION_FOLLOWER_HUNTING_UNDER = 7,
    POPULATION_TURN_DELAY_ROLL_FACES = 10,
    POPULATION_TURN_DELAY_BASE = 1,
    POPULATION_ROLL_KIND_ONCE = 1,
    POPULATION_ROLL_KIND_EACH_ACTOR = 0
};

#define POPULATION_REDUCED_FLAG_OFFSET 70U

typedef int dungeon_depth;
typedef int creature_population_count;
typedef int creature_kind_index;
typedef int creature_variant_index;
typedef int creature_level;

extern unsigned char map_runtime_data;
/* The map builder's marked-level word (0x40A36): when set, stocking
   caps at twenty creatures instead of thirty (catalog section 5). */
#define reduced_population \
    (*(int far *)(&map_runtime_data + POPULATION_REDUCED_FLAG_OFFSET))
/* Game clock (+0x11e) and creature-chain head (+0x13f); section 11. */
#define population_clock (*(int far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GAME_CLOCK_OFFSET))
#define population_head \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))

#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int count_templates_within_level(int kind, int level);
#endif
#ifndef __clang__
extern qmajik_actor far *create_creature();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void add_population_default(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int find_open_position(int far *row, int far *column);
#endif
#ifndef __clang__
extern int drop_hoard();
#endif
#ifndef __clang__
extern int place_cell_payload();
#endif

/* Stocks a level with creatures: level*2+8 of them, capped at thirty
   (twenty on a marked level; catalog section 18).  Kinds roll d22-1
   per creature - or once for all when fixed_kind is 1 - refusing kinds
   1 and 17; each is made at level/3+1 with a rolled variant, armed
   with mode 1 (11 in 20) or 2, and banked until clock + d10 + 1.
   Past level 30, a creature outleveling (level-30)/2 becomes a band
   leader: up to ten more of its kind follow at a level that decays by
   a quarter half the time, are seeded near the leader, and the band
   ends with loot dropped at the leader's feet. */
int populate_level_actors(dungeon_depth depth, int reuse_one_random_kind)
{
    creature_population_count population_index;
    creature_kind_index creature_kind;
    creature_population_count population_limit;
    creature_level band_level;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;
    qmajik_actor far *new_actor;
    qmajik_actor far *actor_chain_tail;
    qmajik_actor far *band_leader;
    register creature_variant_index variant_index;
    creature_population_count band_remaining;

    band_remaining = 0;
    row_pointer = &row;
    column_pointer = &column;
    population_limit =
        depth * POPULATION_LEVEL_MULTIPLIER + POPULATION_BASE_ACTORS;
    population_limit =
        population_limit > POPULATION_NORMAL_LIMIT
            ? POPULATION_NORMAL_LIMIT
            : population_limit;
    if (reduced_population != 0)
        population_limit =
            population_limit > POPULATION_REDUCED_LIMIT
                ? POPULATION_REDUCED_LIMIT
                : population_limit;

    band_leader = 0;

    if (reuse_one_random_kind == POPULATION_ROLL_KIND_ONCE) {
        do {
            creature_kind = random_below(POPULATION_KIND_ROLL_FACES) -
                            POPULATION_KIND_ROLL_BASE;
        } while (creature_kind == POPULATION_EXCLUDED_KIND_ONE ||
                 creature_kind == POPULATION_EXCLUDED_KIND_TWO);
    }

    for (population_index = 0;
         population_index < population_limit;
         ++population_index) {
        if (band_remaining == 0) {
            *row_pointer = *column_pointer = 0;

            if (reuse_one_random_kind == POPULATION_ROLL_KIND_EACH_ACTOR)
                creature_kind = random_below(POPULATION_KIND_ROLL_FACES) -
                                POPULATION_KIND_ROLL_BASE;

            variant_index = count_templates_within_level(
                creature_kind,
                depth / POPULATION_LEVEL_DIVISOR + POPULATION_LEVEL_BASE);
            if (variant_index != 0)
                variant_index = random_below(variant_index) - 1;
            else
                variant_index = QMAJIK_RANDOM_CREATURE_CHOICE;

            new_actor = create_creature(
                creature_kind, variant_index, QMAJIK_RANDOM_CREATURE_CHOICE,
                depth / POPULATION_LEVEL_DIVISOR + POPULATION_LEVEL_BASE);
            if (new_actor == 0) {
                --population_index;
                continue;
            }

            if (random_below(POPULATION_STATE_ROLL_FACES) <
                POPULATION_HUNTING_ROLL_UNDER)
                set_record_state(new_actor, QMAJIK_CREATURE_HUNTING);
            else
                set_record_state(new_actor, QMAJIK_CREATURE_ASLEEP);

            if (depth > POPULATION_BAND_DEPTH_START &&
                band_remaining == 0 &&
                new_actor->level >
                    (depth - POPULATION_BAND_DEPTH_START) /
                        POPULATION_BAND_DEPTH_DIVISOR) {
                band_remaining = random_below(
                                     depth - POPULATION_BAND_DEPTH_START) +
                                 POPULATION_LEVEL_BASE;
                band_remaining =
                    band_remaining > POPULATION_MAXIMUM_BAND_SIZE
                        ? POPULATION_MAXIMUM_BAND_SIZE
                        : band_remaining;
                band_level = new_actor->level;
                band_leader = new_actor;
                set_record_state(band_leader, QMAJIK_CREATURE_HUNTING);
                add_population_default(band_leader);
            }
        } else {
            if (random_below(POPULATION_BAND_DECAY_ROLL_FACES) <
                POPULATION_BAND_DECAY_ROLL_UNDER)
                band_level = band_level -
                             band_level / POPULATION_BAND_DECAY_DIVISOR +
                             POPULATION_BAND_LEVEL_BASE;

            variant_index =
                count_templates_within_level(creature_kind, band_level);
            variant_index = variant_index - 1;
            new_actor = create_creature(
                creature_kind, variant_index,
                QMAJIK_RANDOM_CREATURE_CHOICE, band_level);
            if (new_actor == 0) {
                --population_index;
                band_remaining = 0;
                band_leader = 0;
                continue;
            }

            if (random_below(POPULATION_FOLLOWER_ROLL_FACES) <
                POPULATION_FOLLOWER_HUNTING_UNDER)
                set_record_state(new_actor, QMAJIK_CREATURE_HUNTING);
            else
                set_record_state(new_actor, QMAJIK_CREATURE_ASLEEP);

            --band_remaining;
            if (band_remaining == 0) {
                drop_hoard(
                    band_leader->level,
                    band_leader->level / POPULATION_LEVEL_DIVISOR +
                        POPULATION_LEVEL_BASE,
                    band_leader->row, band_leader->column);
            }

            *row_pointer = band_leader->row;
            *column_pointer = band_leader->column;
            find_open_position(row_pointer, column_pointer);
        }

        if (new_actor == 0) {
            --population_index;
            continue;
        }

        new_actor->stored_moves =
            random_below(POPULATION_TURN_DELAY_ROLL_FACES) +
            population_clock + POPULATION_TURN_DELAY_BASE;
        place_cell_payload(*row_pointer, *column_pointer, new_actor);

        actor_chain_tail = new_actor;
        while (actor_chain_tail->next != 0)
            actor_chain_tail = actor_chain_tail->next;
        actor_chain_tail->next = population_head;
        if (population_head != 0)
            actor_chain_tail->next->previous = actor_chain_tail;
        population_head = new_actor;
    }

    return 0;
}
