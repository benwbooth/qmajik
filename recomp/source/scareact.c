/* Directional fear-action creation and messaging recovered from MAJIK.EXE. */

struct actor_record {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct source_effect {
    char unused_00[0x12];
    int amount;
};

struct shared_actor_state_record {
    char unused_0000[0x135];
    struct actor_record far *focus_actor;
    char unused_0139[10];
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern int direction_from_actor(struct actor_record far *from,
                                struct actor_record far *to);
extern int random_below(int limit);
extern void set_actor_state(struct actor_record far *actor, int state);
extern struct source_effect far *create_actor_effect(
    struct actor_record far *actor, int kind, int amount, int direction,
    int event, int flags);
extern void far *actor_at_line(int first_row, int first_column,
                               int second_row, int second_column);
extern void start_actor_message(char far *buffer, char far *fragment);
extern void append_actor_message(char far *buffer, char far *fragment);
extern void show_actor_message(char far *buffer);
extern char far *actor_name(struct actor_record far *actor);
extern void display_message(char far *message);

char scare_action_message[157];
char scare_action_prefix[] = "the ";
char scare_action_suffix[] = " becomes afraid";
char scare_action_self[] = "you become afraid";

int create_directional_fear_action(struct actor_record far *actor,
                                   struct source_effect far *source)
{
    register int direction;

    direction = direction_from_actor(shared_actor_state.focus_actor, actor);
    if (direction == 0) {
        do {
        } while ((direction = random_below(9)) == 5);
    }

    set_actor_state(actor, 1);
    source = create_actor_effect(actor, 0xa9, source->amount, direction,
                                 0x414, 0x8c);

    if (shared_actor_state.current_actor == actor) {
        display_message(scare_action_self);
    } else if (actor_at_line(shared_actor_state.current_actor->row,
                             shared_actor_state.current_actor->column,
                             actor->row, actor->column) != 0) {
        start_actor_message(scare_action_message, scare_action_prefix);
        append_actor_message(scare_action_message, actor_name(actor));
        append_actor_message(scare_action_message, scare_action_suffix);
        show_actor_message(scare_action_message);
    }
    return 1;
}
