#include "gstate.h"
/* Directional actor movement and collision handling recovered from MAJIK.EXE. */

struct moving_actor {
    char unused_00[8];
    void far *records;
    char unused_0c[4];
    struct moving_actor far *leader;
    char unused_14[0x10];
    int movement_cost;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
};

struct movement_cell {
    unsigned int actor_group;
    char unused_02[4];
    int terrain;
};

typedef struct movement_cell movement_row[50];

struct movement_shared_state {
    char unused_0000[0x10];
    int column_delta[10];
    int row_delta[10];
    char unused_0038[0xd0];
    movement_row far *map;
    char unused_010c[0x37];
    struct moving_actor far *focus_actor;
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
#define movement_column_delta ((int far *)(&nd000a - 20))
#define movement_row_delta ((int far *)(&nd000a))
#define movement_map \
    (*(movement_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define movement_focus_actor \
    (*(struct moving_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define movement_actor_groups \
    (*(unsigned long far * far *)&actor_detach_error)
extern int cell_accepts_object(int row, int column);
extern int cell_transmits_sight(int row, int column);
extern int random_below(int limit);
extern void far *find_record_by_key_8();
extern long find_visible_actor(int focus_row, int focus_column,
                                     int actor_row, int actor_column);
extern int play_sound_effect();
extern int detach_actor_from_cell();
extern int add_actor_to_cell();
extern int actor_minimum_value();
extern int inspect_current_cell();
extern int __abs__(int value);

struct ai_actor {
    char unused_00[8];
    void far *records;
    struct ai_actor far *leader;
    struct ai_actor far *detect_target;
    char unused_14[0x10];
    int movement_counter;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct ai_tick_record {
    char unused_00[10];
    int state;
    char unused_0c[6];
    int destination;
};

#ifdef QMAJIK_FREE_ACTOR_TRANSLATION_UNIT
#define npc_seek_or_despawn(actor, record)                              \
    release_bound_actor((struct actor_record far *)(actor),             \
                        (struct effect_record far *)(record))
#else
extern void npc_seek_or_despawn(struct ai_actor far *actor,
                                struct ai_tick_record far *record);
#endif
extern int direction_from_delta(int row_delta, int column_delta);

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x254c
int npc_seek_wander_tick(struct ai_actor far *actor,
                         struct ai_tick_record far *record)
{
    register int target_row;
    register int target_column;

    if (find_record_by_key_8(actor->records, 0x89) != 0)
        return choose_random_action(actor, record);

    if ((int)(((unsigned)actor->row - actor->leader->row) *
                  ((unsigned)actor->row - actor->leader->row) +
              ((unsigned)actor->column - actor->leader->column) *
                  ((unsigned)actor->column - actor->leader->column)) > 225) {
        npc_seek_or_despawn(actor, record);
        actor->movement_counter++;
        return 1;
    }

    if (actor->detect_target != 0 &&
        (actor->detect_target->flags & 0x80) != 0)
        actor->detect_target = 0;

    if (actor->detect_target != 0) {
        record->state = 0x94;
        record->destination = 2;
        actor->movement_counter++;
        return 1;
    }

    if (record->destination != 0 && (actor->flags & 1) != 0) {
        target_row = record->destination & 0xff;
        target_column = record->destination >> 8;
        try_actor_direction_fallbacks(
            actor, direction_from_delta(target_row - actor->row,
                                        target_column - actor->column));
        if (actor->row == target_row && actor->column == target_column)
            record->destination = 0;
    } else {
        update_actor_rest(actor);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == 0x127b
int move_actor_direction(struct moving_actor far *actor, int direction)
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

    for (step = 0; step < 4; ++step) {
        if (cell_accepts_object(row, column) != 0) {
            starting_row = row;
            starting_column = column;
            if (movement_focus_actor != actor &&
                actor->leader != 0 &&
                __abs__((int)actor->leader->row - row) <= 1 &&
                __abs__((int)actor->leader->column - column) <= 1 &&
                random_below(20) < 11)
                break;
        }

        column = movement_column_delta[direction] + column;
        row = movement_row_delta[direction] + row;
        if (cell_transmits_sight(row, column) != 0)
            continue;

        if (movement_map[row][column].terrain != 3 ||
            find_record_by_key_8(actor->records, 0x87) == 0) {
            if (step == 0 && movement_focus_actor != actor)
                return 0;

            if (random_below(20) < 11 &&
                find_visible_actor(
                    movement_focus_actor->row,
                    movement_focus_actor->column,
                    actor->row, actor->column) != 0)
                play_sound_effect(10);

            detach_actor_from_cell(actor);
            add_actor_to_cell(starting_row, starting_column, actor);
            actor->movement_cost += actor_minimum_value(actor);
            if (movement_focus_actor != actor)
                return 1;

            if ((other = movement_actor_groups[
                     movement_map[row][column].actor_group]) == 0)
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

    if (random_below(20) < 11 &&
        find_visible_actor(
            movement_focus_actor->row,
            movement_focus_actor->column,
            actor->row, actor->column) != 0)
        play_sound_effect(10);

    if (movement_focus_actor == actor) {
        if ((other = movement_actor_groups[
                 movement_map[row][column].actor_group]) != 0)
            inspect_current_cell(other, 1L);
    }
    actor->movement_cost += actor_minimum_value(actor);
    return 1;
}
#endif

#undef movement_actor_groups
#undef movement_focus_actor
#undef movement_map
#undef movement_row_delta
#undef movement_column_delta
