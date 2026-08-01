/* Linked 0x408/0x40b effect construction recovered from MAJIK.EXE. */

struct effect408_actor {
    char unused_0000[0x2b];
    unsigned char row;
    unsigned char column;
};

struct effect408_source {
    char unused_0000[0x12];
    int amount;
};

struct effect408_record {
    char unused_0000[0x0c];
    int active;
};

struct effect408_shared_state {
    char unused_0000[0x143];
    struct effect408_actor far *current_actor;
};

extern struct effect408_shared_state far shared_effect408_state;
extern struct effect408_record far *create_owned_effect408(
    struct effect408_actor far *actor, int kind, int zero,
    int amount, int linked_kind, int final_zero);
extern void schedule_effect408(int zero, struct effect408_actor far *actor,
                               int first_zero, int second_zero,
                               struct effect408_record far *effect,
                               int delay, int event_kind, int final_zero);
extern struct effect408_record far *create_effect408_record(
    int kind, int zero, int amount, int linked_kind, int final_zero);
extern void link_effect408_records(struct effect408_record far *first,
                                   struct effect408_record far *second);
extern void mark_effect408_position(unsigned char kind, int row, int column);
extern void display_message(char far *message);
extern void start_actor_message(char far *destination, char far *text);
extern char far *actor_name(struct effect408_actor far *actor);
extern void append_actor_message(char far *destination, char far *text);

char effect408_message_buffer[160];
char effect408_actor_prefix[] = "the ";
char effect408_player_message[] = "you are affected";
char effect408_actor_suffix[] = " is affected";

int apply_effect408(struct effect408_actor far *actor,
                    struct effect408_source far *source)
{
    struct effect408_record far *second;
    struct effect408_record far *first;
    struct effect408_record far *third;

    first = create_owned_effect408(actor, 0x7f, 0,
                                   source->amount / 4 + 1, 0x408, 0);
    first->active = 1;
    schedule_effect408(0, actor, 0, 0, first,
                       source->amount * 30 + 30, 0x8e, 0);

    second = create_effect408_record(0x7f, 0, source->amount, 0x40b, 0);
    second->active = 1;
    link_effect408_records(first, second);

    third = create_effect408_record(0x49, 0, 6, 0, 0);
    link_effect408_records(second, third);
    mark_effect408_position(0x2b, actor->row, actor->column);

    if (shared_effect408_state.current_actor == actor) {
        display_message(effect408_player_message);
    } else {
        start_actor_message(effect408_message_buffer,
                            effect408_actor_prefix);
        append_actor_message(effect408_message_buffer, actor_name(actor));
        append_actor_message(effect408_message_buffer,
                             effect408_actor_suffix);
        display_message(effect408_message_buffer);
    }
    return 1;
}
