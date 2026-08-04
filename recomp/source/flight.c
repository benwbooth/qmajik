#include "gstate.h"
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

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
#else
extern struct shared_actor_state_record shared_actor_state;
#endif
extern int random_below(int upper);

static char takeoff_message[] = "it takes off flying!";
static char landing_message[] = "it lands!";

int start_flying(struct actor_record far *actor)
{
    if ((actor->status_flags & 0x10) != 0)
        return 0;
    actor->status_flags |= 0x10;
    if (find_visible_actor(shared_actor_state.current_actor->row,
                           shared_actor_state.current_actor->column,
                           shared_actor_state.position_reference->row,
                           shared_actor_state.position_reference->column) != 0)
        write_message_line(takeoff_message);
    ++actor->transition_count;
    return 1;
}

int possibly_land(struct actor_record far *actor)
{
    if ((actor->status_flags & 0x10) == 0 || random_below(20) < 16)
        return 0;
    actor->status_flags &= 0xef;
    if (find_visible_actor(shared_actor_state.current_actor->row,
                           shared_actor_state.current_actor->column,
                           shared_actor_state.position_reference->row,
                           shared_actor_state.position_reference->column) != 0)
        write_message_line(landing_message);
    ++actor->transition_count;
    return 1;
}

#ifdef QMAJIK_C284_TRANSLATION_UNIT
#undef shared_actor_state
#endif
