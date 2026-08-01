/* Actor-state preparation recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x10];
    void far *state_link;
    char unused_14[0x10];
    int accumulated_value;
    char unused_26[7];
    unsigned char flags;
};

extern void initialize_actor_state(struct actor_record far *actor);
extern int actor_minimum_value(struct actor_record far *actor);
extern int continue_actor_state(struct actor_record far *actor);

int prepare_actor_state(struct actor_record far *actor)
{
    register int result;

    if (actor->flags & 2) {
        initialize_actor_state(actor);
        actor->accumulated_value += actor_minimum_value(actor);
        return 0;
    }

    if (actor->state_link == 0)
        initialize_actor_state(actor);
    result = continue_actor_state(actor);
    return result;
}
