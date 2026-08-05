#include "qapi.h"
#include "gstate.h"
/* Directional actor movement and collision handling recovered from MAJIK.EXE. */

/* Contextual row name for the canonical index-cell grid. */
typedef qmajik_index_cell movement_row[QMAJIK_MAP_COLUMNS];

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define movement_column_delta ((int far *)(&movement_and_startup_data - 20))
#define movement_row_delta ((int far *)(&movement_and_startup_data))
#define movement_map \
    (*(movement_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define movement_hero \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The floor-list table pointer stored at 0x40ACA: one far pointer (the
   square's floor chain head) per slot. */
#define movement_floor_lists \
    (*(unsigned long far * far *)&floor_list_table)
#ifndef __clang__
extern int cell_accepts_object(int row, int column);
#endif
#ifndef __clang__
extern int cell_transmits_sight(int row, int column);
#endif
#ifndef __clang__
extern int random_below(int limit);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern long find_visible_actor(int focus_row, int focus_column,
                                     int actor_row, int actor_column);
#endif
#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int detach_actor_from_cell();
#endif
#ifndef __clang__
extern int add_actor_to_cell();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int inspect_current_cell();
#endif
#ifndef __clang__
extern int __abs__(int operand);
#endif

/* Contextual name for the canonical follow/wander effect. */
typedef qmajik_effect_record ai_tick_record;

enum actor_movement_rule {
    ACTOR_SEEK_MAXIMUM_DISTANCE_SQUARED = 225,
    ACTOR_SEEK_QUARRY_MAGNITUDE = 2,
    ACTOR_DIRECTION_MAXIMUM_STEPS = 4,
    ACTOR_QUARRY_ADJACENT_DISTANCE = 1,
    ACTOR_MOVEMENT_ROLL_FACES = 20,
    ACTOR_MOVEMENT_ROLL_UNDER = 11
};

#ifdef QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#define npc_seek_or_despawn(actor, record)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(record))
#else
#ifndef __clang__
extern void npc_seek_or_despawn(qmajik_actor far *actor,
                                ai_tick_record far *record);
#endif
#endif
#ifndef __clang__
extern int direction_from_delta(int row_delta, int column_delta);
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Turn tick of a follower's seek effect: act randomly while a kind-0x89
   (scrambled-movement) effect is attached; despawn/reseek when more
   than fifteen squares (squared distance 225) from the leader; switch
   the effect to handler 0x94 with magnitude 2 once a quarry is fixed;
   otherwise walk toward the goal square packed in the magnitude word. */
int npc_seek_wander_tick(qmajik_actor far *actor,
                         ai_tick_record far *record)
{
    register int target_row;
    register int target_column;

    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0)
        return choose_random_action(actor, record);

    if ((int)(((unsigned)actor->row - actor->leader->row) *
                  ((unsigned)actor->row - actor->leader->row) +
              ((unsigned)actor->column - actor->leader->column) *
                  ((unsigned)actor->column - actor->leader->column)) >
        ACTOR_SEEK_MAXIMUM_DISTANCE_SQUARED) {
        npc_seek_or_despawn(actor, record);
        actor->stored_moves++;
        return 1;
    }

    if (actor->quarry != 0 &&
        (actor->quarry->state_flags & QMAJIK_CREATURE_GONE) != 0)
        actor->quarry = 0;

    if (actor->quarry != 0) {
        record->handler = QMAJIK_HANDLER_FOLLOWER_POSITION;
        record->magnitude = ACTOR_SEEK_QUARRY_MAGNITUDE;
        actor->stored_moves++;
        return 1;
    }

    if (record->magnitude != 0 &&
        (actor->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
        target_row = record->magnitude & QMAJIK_LOW_BYTE_MASK;
        target_column = record->magnitude >> 8;
        try_actor_direction_fallbacks(
            actor, direction_from_delta(target_row - actor->row,
                                        target_column - actor->column));
        if (actor->row == target_row && actor->column == target_column)
            record->magnitude = 0;
    } else {
        update_actor_rest(actor);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_MENU_SYSTEM
/* Walk an actor up to four steps in a direction: stop early beside its
   quarry (55% roll), give up at sight-blocking squares unless a
   kind-0x87 effect lets it pass a doorway (terrain 3), play sound 10
   when the moving actor is visible from the hero's square, and charge
   the move to the actor's banked turn credit.  When the hero moves,
   inspect the floor chain of the landing square. */
int move_actor_direction(qmajik_actor far *actor, int direction)
{
    unsigned long other;
    int step;
    int starting_row;
    int starting_column;
    register int row;
    register int column;

    column = actor->column;
    row = actor->row;
    starting_column = column;
    starting_row = row;

    for (step = 0; step < ACTOR_DIRECTION_MAXIMUM_STEPS; ++step) {
        if (cell_accepts_object(row, column) != 0) {
            starting_row = row;
            starting_column = column;
            if (movement_hero != actor &&
                actor->quarry != 0 &&
                __abs__((int)actor->quarry->row - row) <=
                    ACTOR_QUARRY_ADJACENT_DISTANCE &&
                __abs__((int)actor->quarry->column - column) <=
                    ACTOR_QUARRY_ADJACENT_DISTANCE &&
                random_below(ACTOR_MOVEMENT_ROLL_FACES) <
                    ACTOR_MOVEMENT_ROLL_UNDER)
                break;
        }

        column = movement_column_delta[direction] + column;
        row = movement_row_delta[direction] + row;
        if (cell_transmits_sight(row, column) != 0)
            continue;

        if (movement_map[row][column].terrain != QMAJIK_TERRAIN_WALLED ||
            find_record_by_kind(
                actor->effects, QMAJIK_EFFECT_WALL_PASSAGE) == 0) {
            if (step == 0 && movement_hero != actor)
                return 0;

            if (random_below(ACTOR_MOVEMENT_ROLL_FACES) <
                    ACTOR_MOVEMENT_ROLL_UNDER &&
                find_visible_actor(
                    movement_hero->row,
                    movement_hero->column,
                    actor->row, actor->column) != 0)
                play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

            detach_actor_from_cell(actor);
            add_actor_to_cell(starting_row, starting_column, actor);
            actor->stored_moves += pace_after_effects(actor);
            if (movement_hero != actor)
                return 1;

            if ((other = movement_floor_lists[
                     movement_map[row][column].floor_list]) == 0)
                return 1;
            inspect_current_cell(other, 1L);
            return 1;
        }
    }

    if (cell_accepts_object(row, column) == 0) {
        row = starting_row;
        column = starting_column;
    }
    detach_actor_from_cell(actor);
    add_actor_to_cell(row, column, actor);

    if (random_below(ACTOR_MOVEMENT_ROLL_FACES) <
            ACTOR_MOVEMENT_ROLL_UNDER &&
        find_visible_actor(
            movement_hero->row,
            movement_hero->column,
            actor->row, actor->column) != 0)
        play_sound_effect(QMAJIK_SOUND_NOISE_LONG);

    if (movement_hero == actor) {
        if ((other = movement_floor_lists[
                 movement_map[row][column].floor_list]) != 0)
            inspect_current_cell(other, 1L);
    }
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#undef movement_floor_lists
#undef movement_hero
#undef movement_map
#undef movement_row_delta
#undef movement_column_delta
