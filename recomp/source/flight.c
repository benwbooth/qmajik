/* Flying-status transitions recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x24];
    int transition_count;
    char unused_26[5];
    unsigned char row;
    unsigned char column;
    char unused_2d[3];
    unsigned char status_flags;
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *position_reference;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern long coordinates_differ(int first_row, int first_column,
                               int second_row, int second_column);
extern int random_below(int upper);
extern int write_message_line(char far *text);

int start_flying(struct actor_record far *actor)
{
    if ((actor->status_flags & 0x10) != 0)
        return 0;
    actor->status_flags |= 0x10;
    if (coordinates_differ(shared_actor_state.current_actor->row,
                           shared_actor_state.current_actor->column,
                           shared_actor_state.position_reference->row,
                           shared_actor_state.position_reference->column) != 0)
        write_message_line("it takes off flying!");
    ++actor->transition_count;
    return 1;
}

int possibly_land(struct actor_record far *actor)
{
    if ((actor->status_flags & 0x10) == 0 || random_below(20) < 16)
        return 0;
    actor->status_flags &= 0xef;
    if (coordinates_differ(shared_actor_state.current_actor->row,
                           shared_actor_state.current_actor->column,
                           shared_actor_state.position_reference->row,
                           shared_actor_state.position_reference->column) != 0)
        write_message_line("it lands!");
    ++actor->transition_count;
    return 1;
}
