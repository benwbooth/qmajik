/* Actor directed-walk update recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[8];
    void far *effects;
    char unused_0c[0x18];
    int accumulated_value;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    unsigned char variant;
};

struct action_record {
    char unused_00[0x12];
    int direction;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int key_available(void);
extern int read_key(void);
extern void remove_actor_effect(struct actor_record far *actor,
                                struct action_record far *action);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int random_below(int upper);
extern int try_actor_move(struct actor_record far *actor, int direction);
extern void redraw_current_actor(struct actor_record far *actor);
extern int mark_adjacent_cell(int row, int column, int direction, int mode,
                              unsigned char variant);
extern int adjust_actor_direction(struct actor_record far *actor,
                                  int direction);

int update_actor_directed_walk(struct actor_record far *actor,
                               struct action_record far *action)
{
    int move_result;
    int key;
    int adjustment;
    register int direction;

    if ((key = key_available()) != 0 &&
        (key = read_key()) == 27) {
        remove_actor_effect(actor, action);
        ++actor->accumulated_value;
        return 1;
    }

    if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        while ((direction = random_below(9)) == 5)
            ;
    } else {
        direction = action->direction;
    }

    move_result = try_actor_move(actor, direction);
    if (move_result != 0) {
        if (shared_actor_state.current_actor == actor)
            redraw_current_actor(actor);
        adjustment = mark_adjacent_cell(actor->row, actor->column,
                                        direction, 4, actor->variant);
        if (adjustment != 0) {
            remove_actor_effect(actor, action);
            return 1;
        }
    }

    if (move_result == 0) {
        remove_actor_effect(actor, action);
        mark_adjacent_cell(actor->row, actor->column,
                           direction, 4, actor->variant);
    } else {
        if ((adjustment =
                 adjust_actor_direction(actor, action->direction)) < 0)
            remove_actor_effect(actor, action);
        if (adjustment > 0)
            action->direction = adjustment;
        if (move_result != 0)
            return 1;
    }
    return 0;
}
