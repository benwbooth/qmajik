/* Focused-actor random actions recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x24];
    int value;
    unsigned char subtype;
    unsigned char type;
    unsigned char rank;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

struct source_record {
    char unused_00[0x12];
    int amount;
};

struct focus_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus;
    char unused_0139[0x0a];
    struct actor_record far *current_actor;
};

extern struct focus_state_record focus_state;
extern int random_below(int upper);
extern void perform_focus_action(int type, int subtype, int rank,
                                 int mode, int row, int column);
extern void transfer_focus_action(struct actor_record far *focus,
                                  void far *target);
extern int actor_value_delta(struct actor_record far *actor);

int apply_random_focus_action(int unused_1, int unused_2,
                              void far *target)
{
    if (random_below(20) < 4)
        return 0;

    perform_focus_action(focus_state.focus->type,
                         focus_state.focus->subtype,
                         focus_state.focus->rank,
                         1,
                         focus_state.focus->row,
                         focus_state.focus->column);
    if (focus_state.focus != focus_state.current_actor) {
        if (random_below(20) < 14)
            transfer_focus_action(focus_state.focus, target);
    }
    focus_state.focus->value += actor_value_delta(focus_state.focus);
    return 1;
}

int apply_source_focus_action(struct source_record far *source,
                              int target_offset, int target_segment)
{
    register int mode;

    mode = random_below(20) < 11 ? 0 : 1;
    perform_focus_action(3, mode, source->amount, -1,
                         target_offset, target_segment);
    if (focus_state.focus != focus_state.current_actor &&
        random_below(20) < 5)
        transfer_focus_action(focus_state.focus, source);
    if (focus_state.focus != focus_state.current_actor)
        focus_state.focus->value += actor_value_delta(focus_state.focus);
    return 1;
}
