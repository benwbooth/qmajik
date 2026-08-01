/* Actor touch-action setup recovered from MAJIK.EXE. */

struct actor_status {
    char unused_00[9];
    unsigned char touch_value;
};

struct actor_record {
    char unused_00[0x14];
    struct actor_status far *status;
    char unused_18[0x0c];
    int accumulated_value;
    char unused_26[2];
    unsigned char level;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct target_record {
    char unused_00[8];
    unsigned int kind;
};

struct target_kind_record {
    char unused_00[4];
    unsigned char touch_kind;
    char unused_05[0x1c];
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

struct target_kind_record target_kinds[1];
extern struct shared_actor_state_record far shared_actor_state;
extern int resolve_record_position(struct actor_record far *actor,
                                   unsigned far *row,
                                   unsigned far *column);
extern int total_actor_effect(struct actor_record far *actor, int kind,
                              int value);
extern int actor_minimum_value(struct actor_record far *actor);
extern void display_message(char far *message);
extern int perform_touch_trace(struct target_record far *target,
                               unsigned far *row, unsigned far *column,
                               unsigned old_row, unsigned old_column,
                               int strength, int touch_kind, int mode);

char aborted_message[] = "aborted";

int begin_actor_touch(struct actor_record far *actor,
                      struct target_record far *target)
{
    unsigned old_column;
    unsigned new_row;
    unsigned new_column;
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    int effect_value;
    unsigned position[2];
    unsigned char touch_kind;
    int result;
    register int strength;
    register unsigned old_row;

    position[0] = 0;
    position[1] = 0;
    row_pointer = &position[0];
    column_pointer = &position[1];
    if (resolve_record_position(actor, row_pointer, column_pointer) == 0) {
        if (shared_actor_state.current_actor == actor)
            display_message(aborted_message);
        return 0;
    }

    effect_value = total_actor_effect(actor, 0x41b,
                                      actor->status->touch_value);
    strength = effect_value * 10 + (unsigned)actor->level * 5;
    strength = strength < 10 ? 10 : strength;

    touch_kind = target_kinds[target->kind & 0x7fff].touch_kind;
    new_row = actor->row;
    old_row = *row_pointer;
    new_column = actor->column;
    old_column = *column_pointer;
    *row_pointer = new_row;
    *column_pointer = new_column;
    result = perform_touch_trace(target, row_pointer, column_pointer,
                                 old_row, old_column, strength,
                                 touch_kind, 1);

    if ((actor->flags & 0x80) == 0 &&
        shared_actor_state.current_actor != actor) {
        actor->accumulated_value += actor_minimum_value(actor);
        return 1;
    }
    return result;
}
