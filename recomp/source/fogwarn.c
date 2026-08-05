#include "qapi.h"
#include "gstate.h"
/* Fog-warning predicate recovered from MAJIK.EXE. */

enum fog_warning_rule {
    FOG_WARNING_SKIP_ROLL = 4,
    FOG_MESSAGE_ROLL = 10,
    FOG_FIRST_MESSAGE_LIMIT = 6
};

/* Game-state block view; only the hero pointer is used. */
#define shared_actor_state \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif

/* Warn the hero about fog: skipped for gone actors and freed records;
   three times in four one of two fog messages is printed. */
int warn_about_fog(qmajik_actor far *actor,
                   qmajik_pool_record far *condition)
{
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0 || condition->flags == QMAJIK_RECORD_FREED)
        return 1;
    if (random_below(FOG_WARNING_SKIP_ROLL) - 1 &&
        shared_actor_state.hero == actor) {
        if (random_below(FOG_MESSAGE_ROLL) < FOG_FIRST_MESSAGE_LIMIT)
            write_message_line("the fog obscures your vision!");
        else
            write_message_line("a deep fog rises up!");
    }
    return 0;
}
