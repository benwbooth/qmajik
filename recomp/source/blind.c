#include "qapi.h"
#include "gstate.h"
/* Blindness-status message helper recovered from MAJIK.EXE. */

static char player_can_see_message[] = "you can see again!";
static char actor_can_see_message[] = "the monster can see again";
static char player_not_blind_message[] = "you were not blind!";
static char actor_not_blind_message[] = "it was not blind!";

/* Clear the cannot-see bit (0x80 in the modes byte at +0x30): report
   the recovery -- or that the creature was never blind -- with wording
   picked by whether it is the hero. */
int clear_blindness_status(qmajik_actor far *actor)
{
    if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        if (shared_game_state.hero == actor)
            write_message_line(player_can_see_message);
        else
            write_message_line(actor_can_see_message);
        actor->modes &= QMAJIK_CLEAR_BYTE_BIT_7_MASK;
        return 1;
    }
    if (shared_game_state.hero == actor)
        write_message_line(player_not_blind_message);
    else
        write_message_line(actor_not_blind_message);
    return 0;
}
