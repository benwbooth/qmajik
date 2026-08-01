/* Paired scaled-effect wrappers recovered from MAJIK.EXE. */

struct amount_record {
    char unused_00[0x12];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    void far *position_reference;
    char unused_0139[0x0a];
    void far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern void far *create_positioned_record(int group, int type,
                                          int first, int value,
                                          int second, int third);
extern void apply_position(int row, int column, void far *record);
extern void process_spawned_effect(void far *record,
                                   struct amount_record far *source);

int apply_scaled_effect_one(struct amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = create_positioned_record(9, 2, 0, 1, -1, -1);
    apply_position(row, column, record);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount *= 10;
    process_spawned_effect(record, source);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount /= 10;
    return 1;
}

int apply_scaled_effect_two(struct amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = create_positioned_record(9, 2, 0, 1, -1, -1);
    apply_position(row, column, record);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount *= 10;
    process_spawned_effect(record, source);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount /= 10;
    return 1;
}
