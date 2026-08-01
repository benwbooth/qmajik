/* Focus-actor regeneration and feedback recovered from MAJIK.EXE. */

struct regeneration_stats {
    char unused_00[0x0e];
    int maximum;
    int current;
};

struct regeneration_actor {
    char unused_00[0x14];
    struct regeneration_stats far *stats;
    char unused_18[0x10];
    unsigned char regeneration;
    char unused_29[2];
    unsigned char row;
    unsigned char column;
};

struct regeneration_shared_state {
    char unused_0000[0x135];
    struct regeneration_actor far *focus_actor;
    char unused_0139[0x0a];
    struct regeneration_actor far *current_actor;
};

extern struct regeneration_shared_state shared_regeneration_state;
extern long regeneration_position_difference(int first_row, int first_column,
                                              int second_row,
                                              int second_column);
extern int random_regeneration_below(int limit);
extern char far *regeneration_actor_name(
    struct regeneration_actor far *actor);
extern void format_regeneration_message(char far *buffer, char far *format,
                                        char far *name);
extern void append_regeneration_message(char far *buffer,
                                        char far *fragment);
extern void display_regeneration_message(char far *message);

char regeneration_message_buffer[157];
char regeneration_actor_format[] = "the %s ";
char regeneration_actor_suffix[] = "regenerates!";
char regeneration_player_message[] = "you regenerate";

int regenerate_focus_actor(void)
{
    if (shared_regeneration_state.focus_actor !=
            shared_regeneration_state.current_actor &&
        regeneration_position_difference(
            shared_regeneration_state.current_actor->row,
            shared_regeneration_state.current_actor->column,
            shared_regeneration_state.focus_actor->row,
            shared_regeneration_state.focus_actor->column) != 0L &&
        shared_regeneration_state.focus_actor->stats->current <
            shared_regeneration_state.focus_actor->stats->maximum &&
        random_regeneration_below(10) < 6) {
        format_regeneration_message(
            regeneration_message_buffer, regeneration_actor_format,
            regeneration_actor_name(shared_regeneration_state.focus_actor));
        append_regeneration_message(regeneration_message_buffer,
                                    regeneration_actor_suffix);
        display_regeneration_message(regeneration_message_buffer);
    }

    if (shared_regeneration_state.focus_actor ==
            shared_regeneration_state.current_actor &&
        shared_regeneration_state.focus_actor->stats->current <
            shared_regeneration_state.focus_actor->stats->maximum &&
        random_regeneration_below(10) < 6)
        display_regeneration_message(regeneration_player_message);

    shared_regeneration_state.focus_actor->stats->current +=
        shared_regeneration_state.focus_actor->regeneration / 10 + 1;
    shared_regeneration_state.focus_actor->stats->current =
        shared_regeneration_state.focus_actor->stats->current <
                shared_regeneration_state.focus_actor->stats->maximum
            ? shared_regeneration_state.focus_actor->stats->current
            : shared_regeneration_state.focus_actor->stats->maximum;
    return 0;
}
