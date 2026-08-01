/* Definition-driven protection effect recovered from MAJIK.EXE. */

struct protection_actor {
    char unused_00[0x2b];
    unsigned char row;
    unsigned char column;
};

struct protection_source {
    char unused_00[8];
    unsigned int definition;
    char unused_0a[8];
    int amount;
};

struct protection_definition {
    char unused_00[0x15];
    int effect_kind;
    char unused_17[4];
    char far *description;
    int effect_value;
};

struct protection_record {
    char unused_00[0x0c];
    int active;
};

struct protection_shared_state {
    char unused_0000[0x143];
    struct protection_actor far *current_actor;
};

extern struct protection_definition far protection_definitions[];
extern struct protection_shared_state shared_protection_state;
extern struct protection_record far *create_owned_protection(
    struct protection_actor far *actor, int kind, int zero,
    int amount, int linked_kind, int value);
extern void schedule_protection(int zero, struct protection_actor far *actor,
                                int first_zero, int second_zero,
                                struct protection_record far *effect,
                                int delay, int event_kind, int final_zero);
extern struct protection_record far *create_protection_record(
    int kind, int zero, int amount, int linked_kind, int value);
extern void link_protection_records(struct protection_record far *first,
                                    struct protection_record far *second);
extern void mark_protection_position(unsigned char kind, int row, int column);
extern void start_protection_message(char far *buffer, char far *fragment);
extern void append_protection_message(char far *buffer, char far *fragment);
extern char far *protection_actor_name(struct protection_actor far *actor);
extern void display_protection_message(char far *message);

char protection_message_buffer[157];
char protection_prefix[] = "the ";
char protection_player_message[] = "you are protected";
char protection_suffix[] = " is protected";

int apply_protection(struct protection_actor far *actor,
                     struct protection_source far *source)
{
    struct protection_record far *second;
    struct protection_record far *first;
    register unsigned int definition;

    definition = source->definition & 0x7fff;
    first = create_owned_protection(
        actor, protection_definitions[definition].effect_kind, 0,
        source->amount * -2, 0x411,
        protection_definitions[definition].effect_value);
    first->active = 1;
    schedule_protection(0, actor, 0, 0, first,
                        source->amount * 6, 0x8e, 0);

    second = create_protection_record(
        protection_definitions[definition].effect_kind, 0,
        source->amount << 1, 0x412,
        protection_definitions[definition].effect_value);
    link_protection_records(first, second);
    mark_protection_position(0x2b, actor->row, actor->column);

    if (shared_protection_state.current_actor == actor) {
        display_protection_message(protection_player_message);
    } else {
        start_protection_message(protection_message_buffer,
                                 protection_prefix);
        append_protection_message(protection_message_buffer,
                                  protection_actor_name(actor));
        append_protection_message(protection_message_buffer,
                                  protection_suffix);
        display_protection_message(protection_message_buffer);
    }
    return 1;
}
