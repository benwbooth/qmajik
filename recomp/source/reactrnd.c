/* Random visible-actor reaction recovered from MAJIK.EXE. */

struct reaction_actor {
    char unused_00[8];
    void far *items;
    char unused_0c[0x1b];
    unsigned char kind;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
};

struct reaction_actor_definition {
    char far *description;
    char unused_04[8];
};

struct reaction_shared_state {
    char unused_0000[0x143];
    struct reaction_actor far *current_actor;
};

extern struct reaction_shared_state shared_reaction_state;
extern struct reaction_actor_definition far reaction_actor_definitions[];

char reaction_scream[] = " screams in pain";
char reaction_twitch[] = " jerks and twitches";
char reaction_spin[] = " spins and shrieks";
char reaction_jump[] = " jumps in anger";
char reaction_hiss[] = " hisses";
char reaction_growl[] = " growls";
char reaction_run[] = " considers running away";
char reaction_sway[] = " sways back and forth";
char reaction_aggressive[] = " looks aggressive";
char reaction_flinch[] = " flinches";
char reaction_tantrum[] = " throws a tantrum";
char reaction_moan[] = " moans in agony";
char reaction_charge[] = " charges";
char far *reaction_messages[] = {
    reaction_scream, reaction_twitch, reaction_spin, reaction_jump,
    reaction_hiss, reaction_growl, reaction_run, reaction_sway,
    reaction_aggressive, reaction_flinch, reaction_tantrum,
    reaction_moan, reaction_charge
};
char reaction_blocked_message[] = "The Human";
char reaction_distant_message[] = "It";
char reaction_near_message[] = "The ";
char reaction_message_buffer[157];

extern int actor_can_see(struct reaction_actor far *actor,
                         int row, int column);
extern void far *find_reaction_record(void far *records, int kind);
extern int same_reaction_position(int first_row, int first_column,
                                  int second_row, int second_column);
extern void start_reaction_message(int channel, char near *buffer,
                                   char far *fragment);
extern void append_reaction_message(int channel, char near *buffer,
                                    char far *fragment);
extern int random_reaction_below(int limit);
extern void apply_reaction_result(struct reaction_actor far *actor);
extern void show_reaction_message(int channel, char near *buffer);

int visible_actor_reaction(struct reaction_actor far *actor)
{
    register int choice;

    if (shared_reaction_state.current_actor != actor &&
        actor_can_see(shared_reaction_state.current_actor,
                      actor->row, actor->column) != 0) {
        if (find_reaction_record(actor->items, 0x43d) != 0 &&
            find_reaction_record(shared_reaction_state.current_actor->items,
                                 0x39) == 0) {
            start_reaction_message(6, reaction_message_buffer,
                                   reaction_blocked_message);
        } else {
            if (same_reaction_position(
                    shared_reaction_state.current_actor->row,
                    shared_reaction_state.current_actor->column,
                    actor->row, actor->column) == 0) {
                start_reaction_message(6, reaction_message_buffer,
                                       reaction_distant_message);
            } else {
                start_reaction_message(6, reaction_message_buffer,
                                       reaction_near_message);
                append_reaction_message(
                    6, reaction_message_buffer,
                    reaction_actor_definitions[actor->kind].description);
            }
        }

        choice = random_reaction_below(13) - 1;
        append_reaction_message(6, reaction_message_buffer,
                                reaction_messages[choice]);
        if (choice == 0 || choice == 2 || choice == 5 || choice == 11)
            apply_reaction_result(actor);
        show_reaction_message(6, reaction_message_buffer);
    }
    return 0;
}
