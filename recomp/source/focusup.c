/* Focused-actor update recovered from MAJIK.EXE. */

struct update_record {
    char unused_00[0x12];
    int value;
};

struct actor_record {
    char unused_00[0x24];
    int accumulated_value;
};

struct shared_actor_state {
    char unused_0000[0x135];
    struct actor_record far *focus;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state shared_actor_state;
extern void apply_update_values(int two, int minus_one, int value,
                                int minus_one2, int first, int second);
extern int actor_minimum_value(struct actor_record far *actor);
extern int random_below(int limit);
extern void connect_actor_update(struct actor_record far *actor,
                                 struct update_record far *record);

int update_focused_actor(struct update_record far *record,
                         int first, int second)
{
    apply_update_values(2, -1, record->value, -1, first, second);
    if (shared_actor_state.focus != shared_actor_state.current_actor) {
        shared_actor_state.focus->accumulated_value +=
            actor_minimum_value(shared_actor_state.focus);
        if (random_below(0x14) < 5)
            connect_actor_update(shared_actor_state.focus, record);
    }
    return 1;
}
