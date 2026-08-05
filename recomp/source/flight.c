#include "qapi.h"
#include "gstate.h"
/* Flying-status transitions recovered from MAJIK.EXE. */

enum flying_transition_rule {
    QMAJIK_FLYING_CHECK_FACES = 20,
    QMAJIK_FLYING_REMAINS_UNDER = 16
};
#ifndef __clang__
extern int random_below(int upper);
#endif

static char takeoff_message[] = "it takes off flying!";
static char landing_message[] = "it lands!";

/* Set the flying mode bit (0x10) unless already up; announced when the
   hero can see the acting creature.  Costs one banked move. */
int start_flying(qmajik_actor far *actor)
{
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0)
        return 0;
    actor->modes |= QMAJIK_CREATURE_FLYING;
    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column) != 0)
        write_message_line(takeoff_message);
    ++actor->stored_moves;
    return 1;
}

/* A flyer lands 4 times in 20 per tick, announced the same way. */
int possibly_land(qmajik_actor far *actor)
{
    if ((actor->modes & QMAJIK_CREATURE_FLYING) == 0 ||
        random_below(QMAJIK_FLYING_CHECK_FACES) <
            QMAJIK_FLYING_REMAINS_UNDER)
        return 0;
    actor->modes &= QMAJIK_CLEAR_BYTE_BIT_4_MASK;
    if (find_visible_actor(shared_game_state.hero->row,
                           shared_game_state.hero->column,
                           shared_game_state.focus_actor->row,
                           shared_game_state.focus_actor->column) != 0)
        write_message_line(landing_message);
    ++actor->stored_moves;
    return 1;
}
