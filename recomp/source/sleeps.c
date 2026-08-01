/* Global sleep transition pass recovered from MAJIK.EXE. */

struct actor_record {
    struct actor_record far *next;
    char unused_04[0x0c];
    void far *sleep_link;
    char unused_14[0x13];
    unsigned char actor_kind;
    char unused_28[3];
    unsigned char row;
    unsigned char column;
    unsigned char flags;
};

struct shared_actor_state_record {
    char unused_0000[0x13f];
    struct actor_record far *actors;
    struct actor_record far *current_actor;
};

extern struct shared_actor_state_record shared_actor_state;
extern long coordinates_differ(int first_row, int first_column,
                               int second_row, int second_column);
extern char far *actor_name(struct actor_record far *actor);
extern char far message_buffer[];
extern void format_message(char far *destination, char far *format, ...);
extern void display_message(char far *message);
extern void update_actor_link(struct actor_record far *actor, int mode);

static char opens_eyes_format[] = "the %s opens his eyes!";
static char falls_asleep_format[] = "the %s falls asleep!";

int wake_matching_actors(void)
{
    struct actor_record far *actor;

    actor = shared_actor_state.actors;
    while (actor != 0) {
        if (actor->actor_kind == 5) {
            if (shared_actor_state.current_actor != actor) {
                if ((actor->flags & 2) != 0) {
                    if (coordinates_differ(
                            shared_actor_state.current_actor->row,
                            shared_actor_state.current_actor->column,
                            actor->row, actor->column) != 0) {
                        format_message(message_buffer, opens_eyes_format,
                                       actor_name(actor));
                        display_message(message_buffer);
                    }
                    actor->sleep_link = shared_actor_state.current_actor;
                    update_actor_link(actor, 1);
                }
            }
        }
        actor = actor->next;
    }
    return 0;
}

int put_matching_actors_to_sleep(void)
{
    struct actor_record far *actor;

    actor = shared_actor_state.actors;
    while (actor != 0) {
        if (actor->actor_kind == 5) {
            if (shared_actor_state.current_actor != actor) {
                if (coordinates_differ(
                        shared_actor_state.current_actor->row,
                        shared_actor_state.current_actor->column,
                        actor->row, actor->column) != 0) {
                    format_message(message_buffer, falls_asleep_format,
                                   actor_name(actor));
                    display_message(message_buffer);
                }
                actor->sleep_link = 0;
                update_actor_link(actor, 2);
            }
        }
        actor = actor->next;
    }
    return 0;
}
