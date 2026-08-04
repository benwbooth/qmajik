#include "gstate.h"
/* Named-table selection action recovered from MAJIK.EXE. */

struct named_selection_actor {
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

struct named_selection_shared_state {
    char unused_0000[0x135];
    struct named_selection_actor far *current_actor;
};

#define named_selection_shared \
    (*(struct named_selection_shared_state *)QMAJIK_GAME_DATA_BASE)
extern unsigned char nd004;
#define name_group_table_base ((unsigned char far *)&nd004 + 0x3144)
#define name_groups ((struct name_group far *)name_group_table_base)
extern char far shared_message_buffer[];
#define shared_input_buffer shared_message_buffer
extern int write_message_line();
extern void read_text_input(char far *buffer);
extern int text_different(char far *first, char far *second);
extern void populate_actors(int group, int entry, int amount,
                            int enabled, int row, int column);

char named_selection_prompt[] = "summon monster: which one? ";
char named_selection_missing[] = "no such monster";

int select_named_entry(void far *unused_actor,
                       struct effect_record far *effect)
{
    struct name_entry far *entries;
    register int group;
    register int entry;

    (void)unused_actor;
    write_message_line(named_selection_prompt);
    read_text_input(shared_input_buffer);
    for (group = 0; group < 23; ++group) {
        entries = name_groups[group].entries;
        for (entry = 0; entry < name_groups[group].count; ++entry) {
            if (text_different(entries[entry].name,
                               shared_input_buffer) == 0) {
                populate_actors(group, entry, effect->amount, 1,
                                named_selection_shared.current_actor->row,
                                named_selection_shared.current_actor->column);
                return 1;
            }
        }
    }
    write_message_line(named_selection_missing);
    return 1;
}
