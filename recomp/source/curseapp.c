/* Actor curse-effect application recovered from MAJIK.EXE. */

struct curseapp_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct curseapp_source {
    char unused_00[0x12];
    int amount;
};

struct curseapp_record {
    char unused_00[0x0c];
    int active;
};

struct curseapp_shared_state {
    char unused_0000[0x143];
    struct curseapp_actor far *current_actor;
};

extern struct curseapp_shared_state shared_curseapp_state;
extern struct curseapp_record far *create_owned_curseapp(
    struct curseapp_actor far *actor, int kind, int zero,
    int amount, int linked_kind, int final_zero);
extern void schedule_curseapp(int zero, struct curseapp_actor far *actor,
                              int first_zero, int second_zero,
                              struct curseapp_record far *effect,
                              int delay, int event_kind, int final_zero);
extern struct curseapp_record far *create_curseapp_record(
    int kind, int zero, int amount, int linked_kind, int final_zero);
extern void link_curseapp_records(struct curseapp_record far *first,
                                  struct curseapp_record far *second);
extern void mark_curseapp_position(unsigned char kind, int row, int column);
extern void start_curseapp_message(char far *buffer, char far *fragment);
extern void append_curseapp_message(char far *buffer, char far *fragment);
extern char far *curseapp_actor_name(struct curseapp_actor far *actor);
extern void display_curseapp_message(char far *message);

char curseapp_message_buffer[157];
char curseapp_prefix[] = "the ";
char curseapp_player_message[] = "you are cursed";
char curseapp_suffix[] = " is cursed";

int apply_actor_curse(struct curseapp_actor far *actor,
                      struct curseapp_source far *source)
{
    struct curseapp_record far *second;
    struct curseapp_record far *first;
    struct curseapp_record far *third;

    first = create_owned_curseapp(actor, 0x80, 0,
                                  (source->amount / 5 + 1) * -1,
                                  0x408, 0);
    first->active = 1;
    schedule_curseapp(0, actor, 0, 0, first,
                      source->amount * 20 + 30, 0x8e, 0);

    second = create_curseapp_record(0x80, 0, source->amount * -1,
                                    0x40b, 0);
    second->active = 1;
    link_curseapp_records(first, second);
    third = create_curseapp_record(0x49, 0, 7, 0, 0);
    link_curseapp_records(second, third);
    mark_curseapp_position(0x70, actor->row, actor->column);

    if (shared_curseapp_state.current_actor == actor) {
        display_curseapp_message(curseapp_player_message);
    } else {
        start_curseapp_message(curseapp_message_buffer, curseapp_prefix);
        append_curseapp_message(curseapp_message_buffer,
                                curseapp_actor_name(actor));
        append_curseapp_message(curseapp_message_buffer, curseapp_suffix);
        display_curseapp_message(curseapp_message_buffer);
    }
    return 1;
}
