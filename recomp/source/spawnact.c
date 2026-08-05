#include "qapi.h"
#include "gstate.h"
/* Actor population and placement recovered from MAJIK.EXE. */

enum actor_spawn_rule {
    ACTOR_SPAWN_TIMED_KIND = 7,
    ACTOR_SPAWN_RANDOM_CHOICE = -1,
    ACTOR_SPAWN_TIMED_LEVEL_ROLL = 10,
    ACTOR_SPAWN_TIMED_LEVEL_BASE = 20,
    ACTOR_SPAWN_POPULATION_LIMIT = 50,
    ACTOR_SPAWN_STRENGTH_DIVISOR = 6,
    ACTOR_SPAWN_EFFECT_ROLL_FACES = 100,
    ACTOR_SPAWN_EFFECT_ROLL_UNDER = 51,
    ACTOR_SPAWN_FIRST_TURN_DELAY = 2,
    ACTOR_SPAWN_OPTIONAL_EFFECT_INDEX = 149
};

#define ACTOR_SPAWN_OPTIONAL_EFFECT \
    (QMAJIK_MASTER_VARIANT_MARK | ACTOR_SPAWN_OPTIONAL_EFFECT_INDEX)

extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define spawn_grid \
    (*(qmajik_index_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* The creature-list table pointer at 0x40ACE (floor_list_table + 4):
   one far pointer -- the creature standing there -- per slot.  The name
   is kept for the umbrella units that #undef it. */
#define spawn_terrain_definitions \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#ifndef __clang__
extern int pick_map_target();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_actor far *create_spawn_actor(
    void far *kind, int variant, int strength);
#endif
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void prepare_spawn_coordinates(int far *row, int far *column);
#endif
#endif
#ifndef __clang__
extern int place_cell_payload();
#endif

#define timed_effect_text_buffer shared_message_buffer
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_actor far *create_creature();
#endif
#endif
#ifndef __clang__
extern int find_open_position();
#endif
#ifndef __clang__
extern int place_cell_payload();
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
static char timed_effect_failed[] = "nothing arrives, WHEW!";
static char timed_effect_appears[] = "you feel the air displace";

/* Delayed arrival: make a class-7 creature at level 20+d10; announce
   it when the hero has a path to the acting creature's square; find an
   open square near there, set the newcomer hunting, schedule its first
   act one move ahead of the clock (charging the summoner a move too,
   unless the summoner is the hero), place it, and link it into the
   creatures-alive chain. */
int spawn_timed_context_effect(void)
{
    qmajik_actor far *record;
    int far *row_pointer;
    int far *column_pointer;
    int row;
    int column;

    record = create_creature(
        ACTOR_SPAWN_TIMED_KIND,
        ACTOR_SPAWN_RANDOM_CHOICE,
        ACTOR_SPAWN_RANDOM_CHOICE,
        random_below(ACTOR_SPAWN_TIMED_LEVEL_ROLL) +
            ACTOR_SPAWN_TIMED_LEVEL_BASE);
    if (record == 0) {
        strcpy(timed_effect_text_buffer, timed_effect_failed);
        write_message_line(timed_effect_text_buffer);
        goto finished;
    }

    if (can_see_coordinate(
            shared_game_state.hero,
            shared_game_state.focus_actor->row,
            shared_game_state.focus_actor->column) != 0)
        write_message_line(timed_effect_appears);

    row_pointer = &row;
    column_pointer = &column;
    *row_pointer = shared_game_state.focus_actor->row;
    *column_pointer = shared_game_state.focus_actor->column;
    find_open_position(row_pointer, column_pointer);

    set_record_state(record, QMAJIK_STATE_START_HUNTING);
    record->stored_moves =
        pace_after_effects(record) + shared_game_state.game_clock;
    if (shared_game_state.focus_actor != shared_game_state.hero)
        shared_game_state.focus_actor->stored_moves +=
            pace_after_effects(shared_game_state.focus_actor);

    place_cell_payload(*row_pointer, *column_pointer, record);
    record->next = shared_game_state.creature_list;
    if (shared_game_state.creature_list != 0)
        record->next->previous = record;
    shared_game_state.creature_list = record;

finished:
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ACTOR_SYSTEM
#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define missing_spawn_terrain_message ((char near *)&bestiary_data + 17381)
#else
static char missing_spawn_terrain_message[] = "missing spawn terrain";
#endif

/* Stock creatures of a kind: a negative request derives the count from
   strength/6 up to the fifty-creature cap and, when the hero is acting,
   picks a target square and fixes the hero's quarry on the creature
   standing there.  Each newcomer may lose a kind-0x8095 effect chain
   (even chance), starts hunting with the acting creature's quarry, is
   scheduled two turns ahead, placed on an open square near the target,
   and linked into the creatures-alive chain. */
int populate_actors(kind, strength, requested, row_argument, column_argument)
void far *kind;
int strength;
int requested;
int row_argument;
int column_argument;
{
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    qmajik_actor far *created;
    qmajik_actor far *scan;
    void far *related;
    register int count;
    register int index;

    count = requested;
    row_address = &row;
    column_address = &column;
    row = row_argument;
    column = column_argument;

    if (count < 0) {
        count = 0;
        scan = shared_game_state.creature_list;
        while (scan != 0) {
            count++;
            scan = scan->next;
        }
        count = ACTOR_SPAWN_POPULATION_LIMIT - count;
        count = strength / ACTOR_SPAWN_STRENGTH_DIVISOR < count
            ? strength / ACTOR_SPAWN_STRENGTH_DIVISOR : count;
        if (count <= 0)
            return 0;

        if (shared_game_state.focus_actor == shared_game_state.hero) {
            pick_map_target(shared_game_state.hero,
                                     row_address, column_address);
            if (spawn_terrain_definitions
                    [spawn_grid[*row_address]
                         [*column_address].creature] != 0) {
                shared_game_state.hero->quarry =
                    spawn_terrain_definitions
                        [spawn_grid[*row_address]
                             [*column_address].creature];
            }
            else {
                write_message_line(missing_spawn_terrain_message);
                return 0;
            }
        }
    }
    else {
        row = row_argument;
        column = column_argument;
    }

    index = 0;
    while (index < count) {
        created = create_spawn_actor(
            kind, ACTOR_SPAWN_RANDOM_CHOICE, strength);
        if (created != 0) {
            if (random_below(ACTOR_SPAWN_EFFECT_ROLL_FACES) <
                    ACTOR_SPAWN_EFFECT_ROLL_UNDER) {
                if ((related = find_record_by_kind(
                         created->effects,
                         ACTOR_SPAWN_OPTIONAL_EFFECT)) != 0)
                    detach_and_free_effect(created, related);
            }
            play_sound_effect(QMAJIK_SOUND_PAIRS_DESCENDING);
            set_record_state(created, QMAJIK_STATE_START_HUNTING);
            created->stored_moves = shared_game_state.game_clock +
                ACTOR_SPAWN_FIRST_TURN_DELAY;
            created->quarry = shared_game_state.focus_actor->quarry;
            prepare_spawn_coordinates(row_address, column_address);
            created->next = shared_game_state.creature_list;
            if (shared_game_state.creature_list != 0)
                created->next->previous = created;
            shared_game_state.creature_list = created;
            place_cell_payload(*row_address, *column_address, created);
        }
        index++;
    }
    return 1;
}
#endif

#undef ACTOR_SPAWN_OPTIONAL_EFFECT
#undef spawn_grid
