#include "gstate.h"
/* Blindness-status message helper recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x30];
    unsigned char status_flags;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)

static char player_can_see_message[] = "you can see again!";
static char actor_can_see_message[] = "the monster can see again";
static char player_not_blind_message[] = "you were not blind!";
static char actor_not_blind_message[] = "it was not blind!";

int clear_blindness_status(struct actor_record far *actor)
{
    if ((actor->status_flags & 0x80) != 0) {
        if (shared_actor_state.current_actor == actor)
            write_message_line(player_can_see_message);
        else
            write_message_line(actor_can_see_message);
        actor->status_flags &= 0x7f;
        return 1;
    }
    if (shared_actor_state.current_actor == actor)
        write_message_line(player_not_blind_message);
    else
        write_message_line(actor_not_blind_message);
    return 0;
}
