#include "gstate.h"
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

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern void far *create_generated_actor(int group, int type,
                                          int first, int value,
                                          int second, int third);
extern int place_map_object();
extern int apply_light();

int apply_scaled_effect_one(struct amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = create_generated_actor(9, 2, 0, 1, -1, -1);
    place_map_object(row, column, record);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount *= 10;
    apply_light(record, source);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount /= 10;
    return 1;
}

int apply_scaled_effect_two(struct amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = create_generated_actor(9, 2, 0, 1, -1, -1);
    place_map_object(row, column, record);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount *= 10;
    apply_light(record, source);
    if (shared_actor_state.position_reference !=
        shared_actor_state.current_actor)
        source->amount /= 10;
    return 1;
}
