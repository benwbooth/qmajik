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

extern struct movement_shared_state movement_shared;
extern unsigned long far *movement_actor_groups;
extern int movement_cell_open(int row, int column);
extern int movement_position_blocked(int row, int column);
extern int movement_random(int limit);
extern void far *find_movement_record(void far *records, int kind);
extern long movement_actors_adjacent(int focus_row, int focus_column,
                                     int actor_row, int actor_column);
extern void select_movement_mode(int mode);
extern void remove_moving_actor(struct moving_actor far *actor);
extern void place_moving_actor(int row, int column,
                               struct moving_actor far *actor);
extern int calculate_movement_cost(struct moving_actor far *actor);
extern void affect_movement_group(unsigned long actor, long value);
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

extern void far *find_ai_record(void far *records, int kind);
extern int object_wander_random_direction(struct ai_actor far *actor,
                                          struct ai_tick_record far *record);
extern void npc_seek_or_despawn(struct ai_actor far *actor,
                                struct ai_tick_record far *record);
extern int direction_from_delta(int row_delta, int column_delta);
extern void move_ai_actor(struct ai_actor far *actor, int direction);
extern void update_idle_ai_actor(struct ai_actor far *actor);

int npc_seek_wander_tick(struct ai_actor far *actor,
                         struct ai_tick_record far *record)
{
    register int target_row;
    register int target_column;

    if (find_ai_record(actor->records, 0x89) != 0)
        return object_wander_random_direction(actor, record);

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
        move_ai_actor(actor,
                      direction_from_delta(target_row - actor->row,
                                           target_column - actor->column));
        if (actor->row == target_row && actor->column == target_column)
            record->destination = 0;
    } else {
        update_idle_ai_actor(actor);
    }
    return 1;
}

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
        if (movement_cell_open(row, column) != 0) {
            starting_row = row;
            starting_column = column;
            if (movement_shared.focus_actor != actor &&
                actor->leader != 0 &&
                __abs__((int)actor->leader->row - row) <= 1 &&
                __abs__((int)actor->leader->column - column) <= 1 &&
                movement_random(20) < 11)
                break;
        }

        column = movement_shared.column_delta[direction] + column;
        row = movement_shared.row_delta[direction] + row;
        if (movement_position_blocked(row, column) != 0)
            continue;

        if (movement_shared.map[row][column].terrain != 3 ||
            find_movement_record(actor->records, 0x87) == 0) {
            if (step == 0 && movement_shared.focus_actor != actor)
                return 0;

            if (movement_random(20) < 11 &&
                movement_actors_adjacent(
                    movement_shared.focus_actor->row,
                    movement_shared.focus_actor->column,
                    actor->row, actor->column) != 0)
                select_movement_mode(10);

            remove_moving_actor(actor);
            place_moving_actor(starting_row, starting_column, actor);
            actor->movement_cost += calculate_movement_cost(actor);
            if (movement_shared.focus_actor != actor)
                return 1;

            if ((other = movement_actor_groups[
                     movement_shared.map[row][column].actor_group]) == 0)
                return 1;
            affect_movement_group(other, 1L);
            return 1;
        }
    }

    if (movement_cell_open(row, column) == 0) {
        row = starting_row;
        column = starting_column;
    }
    remove_moving_actor(actor);
    place_moving_actor(row, column, actor);

    if (movement_random(20) < 11 &&
        movement_actors_adjacent(
            movement_shared.focus_actor->row,
            movement_shared.focus_actor->column,
            actor->row, actor->column) != 0)
        select_movement_mode(10);

    if (movement_shared.focus_actor == actor) {
        if ((other = movement_actor_groups[
                 movement_shared.map[row][column].actor_group]) != 0)
            affect_movement_group(other, 1L);
    }
    actor->movement_cost += calculate_movement_cost(actor);
    return 1;
}
