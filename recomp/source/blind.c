/* Blindness-status message helper recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x30];
    unsigned char status_flags;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int write_message_line(char far *text);

int clear_blindness_status(struct actor_record far *actor)
{
    if ((actor->status_flags & 0x80) != 0) {
        if (shared_actor_state.current_actor == actor)
            write_message_line("you can see again!");
        else
            write_message_line("the monster can see again");
        actor->status_flags &= 0x7f;
        return 1;
    }
    if (shared_actor_state.current_actor == actor)
        write_message_line("you were not blind!");
    else
        write_message_line("it was not blind!");
    return 0;
}
