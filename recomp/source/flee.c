#include "qapi.h"
#include "gstate.h"
/* Actor fleeing update recovered from MAJIK.EXE. */

enum flee_update_rule {
    FLEE_RECOVERY_ROLL_FACES = 10,
    FLEE_RECOVERY_THRESHOLD = 4,
    FLEE_SCROLL_MODE = 4
};
#ifndef QMAJIK_NATIVE_DATA_STAT
char flee_message_buffer[160];
#endif
#ifndef __clang__
extern int try_actor_direction_fallbacks(qmajik_actor far *actor,
                                         int direction);
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int record_is_in_view();
#endif
#ifndef __clang__
extern int adjust_scrolling_view(int row, int column, int direction,
                                 int mode, unsigned char glyph);
#endif
#ifndef __clang__
extern int refresh_actor_view_edges();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char regained_control_message[] =
    "you are more in control of your feet";
static char actor_prefix[] = "the ";
static char actor_regained_control_suffix[] =
    " has regained control over it's feet";
static char still_running_message[] = "you are still running away";
#endif

/* Run the actor one step along its flee direction; four times in ten it
   regains control (the action is removed and reported when visible),
   otherwise a fleeing hero keeps running and the view scrolls after it. */
int update_actor_fleeing(qmajik_actor far *actor,
                         qmajik_effect_record far *action)
{
    try_actor_direction_fallbacks(actor, action->magnitude);
    if (random_below(FLEE_RECOVERY_ROLL_FACES) < FLEE_RECOVERY_THRESHOLD) {
        if (shared_game_state.hero == actor) {
            write_message_line(regained_control_message);
        } else if (find_visible_actor(
                       shared_game_state.hero->row,
                       shared_game_state.hero->column,
                       actor->row, actor->column) != 0) {
            strcpy(flee_message_buffer, actor_prefix);
            strcat(flee_message_buffer, describe_related_owner(actor));
            strcat(flee_message_buffer,
                                 actor_regained_control_suffix);
            write_message_line(flee_message_buffer);
        }
        detach_and_free_effect(actor, action);
    } else if (shared_game_state.hero == actor) {
        if (record_is_in_view(shared_game_state.hero) == 0)
            adjust_scrolling_view(actor->row, actor->column,
                                  action->magnitude,
                                  FLEE_SCROLL_MODE, actor->glyph);
        refresh_actor_view_edges(actor);
        write_message_line(still_running_message);
    }
    return 1;
}
