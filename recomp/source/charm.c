#include "qapi.h"
#include "gstate.h"
/* Random charm escape recovered from MAJIK.EXE. */

enum charm_escape_rule {
    CHARM_ESCAPE_ROLL_FACES = 20,
    CHARM_ESCAPE_ROLL_UNDER = 2
};
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int set_record_state();
#endif
#ifndef __clang__
extern int object_attempt_step();
#endif
#ifndef __clang__
extern int update_actor_rest();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char charmed_text[] = "you are still charmed";
#endif

/* One-in-ten chance the charmed actor breaks free for a step: it walks
   one square in a random direction (5 is the no-move code and is
   rerolled) and pays for its move.  Returns 1 when the stumble fired. */
int possibly_escape_charm(void far *actor)
{
    int direction;

    if (random_below(CHARM_ESCAPE_ROLL_FACES) < CHARM_ESCAPE_ROLL_UNDER) {
        if (shared_game_state.hero == actor) {
            write_message_line(charmed_text);
            set_record_state(actor, QMAJIK_CREATURE_HUNTING);
        }
        while ((direction = random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
               QMAJIK_DIRECTION_CENTER)
            ;
        object_attempt_step(actor, direction);
        update_actor_rest(actor);
        return 1;
    }
    return 0;
}
