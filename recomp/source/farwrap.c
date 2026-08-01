extern void reset_runtime_one(void);
extern void reset_runtime_two(void);
extern void reset_runtime_three(void);
extern void printf(char far *text);
extern void write_message_line(char far *text);
extern void exit(int status);
extern void play_sound_effect(int effect);

char message_0163[] = "";
char message_016c[] = "";
char message_03a1[] = "";

void reset_and_select_mode_one(void)
{
    reset_runtime_one();
    reset_runtime_two();
    reset_runtime_three();
    printf(message_0163);
    exit(1);
}

int select_mode_six_and_show_text(void)
{
    play_sound_effect(6);
    write_message_line(message_03a1);
    return 1;
}

struct current_action_record {
    char unused[0x35];
};

extern struct current_action_record far *current_action_record;
extern void apply_current_action(struct current_action_record far *record,
                                 int first, int second);

int apply_current_action_pair(int unused_1, int unused_2,
                              int first, int second)
{
    apply_current_action(current_action_record, first, second);
    return 1;
}

extern void apply_first_operation(void far *first, void far *second);
extern void apply_second_operation(void far *first, void far *second);

int apply_two_operations(void far *first, void far *second)
{
    apply_first_operation(first, second);
    apply_second_operation(first, second);
    return 0;
}

struct accumulated_record {
    char unused[0x24];
    int value;
};

extern int calculate_record_value(struct accumulated_record far *record);

int accumulate_record_value(struct accumulated_record far *record)
{
    write_message_line(message_016c);
    record->value += calculate_record_value(record);
    return 1;
}
