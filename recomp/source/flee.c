#include "gstate.h"
/* Actor fleeing update recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
    unsigned char variant;
};

struct action_record {
    char unused_00[0x12];
    int direction;
};

struct shared_actor_state_record {
    char unused_0000[0x143];
    struct actor_record far *current_actor;
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
#ifndef QMAJIK_NATIVE_DATA_STAT
char flee_message_buffer[160];
#endif
extern int try_actor_direction_fallbacks(struct actor_record far *actor,
                                         int direction);
extern int random_below();
extern int write_message_line();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern char far *describe_related_owner();
extern int remove_actor_effect_chain();
extern int record_is_in_view();
extern int adjust_scrolling_view(int row, int column, int direction,
                                 int mode, unsigned char variant);
extern int refresh_actor_view_edges();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char regained_control_message[] =
    "you are more in control of your feet";
static char actor_prefix[] = "the ";
static char actor_regained_control_suffix[] =
    " has regained control over it's feet";
static char still_running_message[] = "you are still running away";
#endif

int update_actor_fleeing(struct actor_record far *actor,
                         struct action_record far *action)
{
    try_actor_direction_fallbacks(actor, action->direction);
    if (random_below(10) < 4) {
        if (shared_actor_state.current_actor == actor) {
            write_message_line(regained_control_message);
        } else if (find_visible_actor(
                       shared_actor_state.current_actor->row,
                       shared_actor_state.current_actor->column,
                       actor->row, actor->column) != 0) {
            strcpy(flee_message_buffer, actor_prefix);
            strcat(flee_message_buffer, describe_related_owner(actor));
            strcat(flee_message_buffer,
                                 actor_regained_control_suffix);
            write_message_line(flee_message_buffer);
        }
        remove_actor_effect_chain(actor, action);
    } else if (shared_actor_state.current_actor == actor) {
        if (record_is_in_view(shared_actor_state.current_actor) == 0)
            adjust_scrolling_view(actor->row, actor->column,
                               action->direction, 4, actor->variant);
        refresh_actor_view_edges(actor);
        write_message_line(still_running_message);
    }
    return 1;
}
