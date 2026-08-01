/* Randomized intoxication/status changes recovered from MAJIK.EXE. */

struct intoxication_status {
    char unused_0000[6];
    unsigned char first_attribute;
    unsigned char second_attribute;
    char unused_0008[0x11];
    unsigned char intoxication;
};

struct intoxication_actor {
    char unused_0000[0x14];
    struct intoxication_status far *status;
    char unused_0018[0x13];
    unsigned char row;
    unsigned char column;
};

struct intoxication_shared_state {
    char unused_0000[0x143];
    struct intoxication_actor far *current_actor;
};

extern struct intoxication_shared_state far shared_intoxication_state;
extern int random_below(int upper);
extern void display_message(char far *message);
extern int actor_is_visible_from(struct intoxication_actor far *viewer,
                                 int row, int column);
extern void start_actor_message(char far *destination, char far *text);
extern char far *actor_name(struct intoxication_actor far *actor);
extern void append_actor_message(char far *destination, char far *text);
extern void refresh_actor_display(struct intoxication_actor far *actor);

char intoxication_message_buffer[160];
char intoxication_prefix[] = "the ";
char intoxication_seen_suffix[] = " looks unsteady";
char intoxication_first_message[] = "you feel light-headed";
char intoxication_second_message[] = "you feel less inhibited";
char intoxication_third_message[] = "you feel clumsy";
char intoxication_fourth_message[] = "you feel confused";

int apply_random_intoxication(struct intoxication_actor far *actor)
{
    if (random_below(20) < 11) {
        if (shared_intoxication_state.current_actor == actor) {
            display_message(intoxication_first_message);
        } else if (actor_is_visible_from(
                       shared_intoxication_state.current_actor,
                       actor->row, actor->column) != 0) {
            start_actor_message(intoxication_message_buffer,
                                intoxication_prefix);
            append_actor_message(intoxication_message_buffer,
                                 actor_name(actor));
            append_actor_message(intoxication_message_buffer,
                                 intoxication_seen_suffix);
            display_message(intoxication_message_buffer);
        }

        if (random_below(20) < 11) {
            if (shared_intoxication_state.current_actor == actor)
                display_message(intoxication_second_message);
            ++actor->status->intoxication;
        }
        if (random_below(20) < 11) {
            if (shared_intoxication_state.current_actor == actor)
                display_message(intoxication_third_message);
            --actor->status->first_attribute;
        }
        if (random_below(20) < 11) {
            if (shared_intoxication_state.current_actor == actor)
                display_message(intoxication_fourth_message);
            --actor->status->second_attribute;
        }

        if (shared_intoxication_state.current_actor == actor)
            refresh_actor_display(actor);
    }
    return 0;
}
