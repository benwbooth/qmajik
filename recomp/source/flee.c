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

extern struct shared_actor_state_record shared_actor_state;
char flee_message_buffer[160];
extern int try_actor_direction_fallbacks(struct actor_record far *actor,
                                         int direction);
extern int random_below(int upper);
extern void display_message(char far *message);
extern long coordinates_differ(int first_row, int first_column,
                               int second_row, int second_column);
extern void start_actor_message(char far *buffer, char far *fragment);
extern void append_actor_message(char far *buffer, char far *fragment);
extern char far *actor_name(struct actor_record far *actor);
extern void remove_actor_effect(struct actor_record far *actor,
                                struct action_record far *action);
extern int actor_has_active_move(struct actor_record far *actor);
extern int mark_adjacent_cell(int row, int column, int direction, int mode,
                              unsigned char variant);
extern void redraw_current_actor(struct actor_record far *actor);

static char regained_control_message[] =
    "you are more in control of your feet";
static char actor_prefix[] = "the ";
static char actor_regained_control_suffix[] =
    " has regained control over it's feet";
static char still_running_message[] = "you are still running away";

int update_actor_fleeing(struct actor_record far *actor,
                         struct action_record far *action)
{
    try_actor_direction_fallbacks(actor, action->direction);
    if (random_below(10) < 4) {
        if (shared_actor_state.current_actor == actor) {
            display_message(regained_control_message);
        } else if (coordinates_differ(
                       shared_actor_state.current_actor->row,
                       shared_actor_state.current_actor->column,
                       actor->row, actor->column) != 0) {
            start_actor_message(flee_message_buffer, actor_prefix);
            append_actor_message(flee_message_buffer, actor_name(actor));
            append_actor_message(flee_message_buffer,
                                 actor_regained_control_suffix);
            display_message(flee_message_buffer);
        }
        remove_actor_effect(actor, action);
    } else if (shared_actor_state.current_actor == actor) {
        if (actor_has_active_move(shared_actor_state.current_actor) == 0)
            mark_adjacent_cell(actor->row, actor->column,
                               action->direction, 4, actor->variant);
        redraw_current_actor(actor);
        display_message(still_running_message);
    }
    return 1;
}
