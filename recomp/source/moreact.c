/* Small action and selection routines recovered from MAJIK.EXE. */

extern void select_runtime_mode(int mode);
extern void show_text(char far *text);

struct compact_position {
    char unused[0x0d];
    unsigned char row;
    unsigned char column;
};

extern void apply_position(int row, int column, void far *owner);
extern int visit_chained_owner_actions(void far *owner, int wanted_kind);

int apply_mode_four_action(void far *owner,
                           struct compact_position far *position)
{
    select_runtime_mode(4);
    apply_position(position->row, position->column, owner);
    visit_chained_owner_actions(owner, 0x419);
    return 0;
}

char message_0034[] = "";
char message_0233[] = "";

extern void far * far selected_record;
extern void far * far active_record;

int show_if_selected_record(void)
{
    select_runtime_mode(0x13);
    if (selected_record == active_record)
        show_text(message_0034);
    return 0;
}

struct accumulated_value {
    char unused[0x24];
    int value;
};

extern int calculate_record_value(struct accumulated_value far *record);

int update_active_record_value(struct accumulated_value far *record)
{
    if (active_record == record)
        show_text(message_0233);
    record->value += calculate_record_value(record);
    return 1;
}

extern int random_below(int upper);
extern int apply_random_action(int first, int second, int action);

int choose_random_action(int first, int second)
{
    register int action;

    if (random_below(10) < 6)
        return 0;
    do {
    } while ((action = random_below(9)) == 5);
    return apply_random_action(first, second, action);
}

char message_04d7[] = "";

struct selected_actor_record {
    char unused[0x2f];
    unsigned char level;
};

struct threshold_value_record {
    char unused[0x12];
    int value;
};

extern struct selected_actor_record far * far selected_actor;

int add_high_level_value(void far *candidate,
                         struct threshold_value_record far *record,
                         int value)
{
    if (selected_actor->level >= 6) {
        if (active_record == candidate)
            show_text(message_04d7);
        return record->value + value;
    }
    return value;
}

int add_low_level_value(void far *candidate,
                        struct threshold_value_record far *record,
                        int value)
{
    if (selected_actor->level <= 3) {
        if (active_record == candidate)
            show_text(message_04d7);
        return record->value + value;
    }
    return value;
}
