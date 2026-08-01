/* Named-table selection action recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct effect_record {
    char unused_00[0x12];
    int amount;
};

struct name_entry {
    char far *name;
    char unused_04[46];
};

struct name_group {
    struct name_entry far *entries;
    int count;
    char unused_06[6];
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern struct name_group far name_groups[23];
extern char far shared_input_buffer[];
extern void display_message(char far *message);
extern void read_input_text(char far *buffer);
extern int far_string_compare(char far *first, char far *second);
extern void create_named_selection(int group, int entry, int amount,
                                   int enabled, int row, int column);

char named_selection_prompt[] = "name the selection";
char named_selection_missing[] = "that name is unknown";

int select_named_entry(void far *unused_actor,
                       struct effect_record far *effect)
{
    struct name_entry far *entries;
    register int group;
    register int entry;

    (void)unused_actor;
    display_message(named_selection_prompt);
    read_input_text(shared_input_buffer);
    for (group = 0; group < 23; ++group) {
        entries = name_groups[group].entries;
        for (entry = 0; entry < name_groups[group].count; ++entry) {
            if (far_string_compare(entries[entry].name,
                                   shared_input_buffer) == 0) {
                create_named_selection(group, entry, effect->amount, 1,
                                       shared_actor_state.current_actor->row,
                                       shared_actor_state.current_actor->column);
                return 1;
            }
        }
    }
    display_message(named_selection_missing);
    return 1;
}
