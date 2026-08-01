/* Definition-driven light effect recovered from MAJIK.EXE. */

struct light_position {
    char unused_00[0x0d];
    unsigned char row;
    unsigned char column;
};

struct light_source {
    char unused_00[8];
    unsigned int definition;
    char unused_0a[8];
    int amount;
};

struct light_definition {
    char unused_00[0x15];
    int effect_kind;
    char unused_17[2];
    int duration;
    char far *description;
    int unused_1f;
};

struct light_record {
    char unused_00[0x0c];
    int active;
};

struct light_shared_state {
    char unused_0000[0x143];
    void far *current_actor;
};

extern struct light_definition far light_definitions[];
extern struct light_shared_state shared_light_state;
extern struct light_record far *create_owned_light(
    struct light_position far *position, int kind, int zero,
    int amount, int linked_kind, int value);
extern struct light_record far *create_light_record(
    int kind, int zero, int amount, int linked_kind, int value);
extern void link_light_records(struct light_record far *first,
                               struct light_record far *second);
extern int light_position_is_visible(int row, int column);
extern int actor_can_see_light(void far *actor, int row, int column);
extern void format_light_message(char far *buffer, char far *format,
                                 char far *description);
extern void display_light_message(char far *message);
extern void apply_light_record(struct light_position far *position,
                               struct light_record far *record);
extern void schedule_light(int first_zero, int second_zero, int third_zero,
                           struct light_position far *position,
                           struct light_record far *record,
                           int delay, int event_kind, int final_zero);

char light_message_buffer[157];
char light_message_format[] = "you see the light %s";

int apply_light(struct light_position far *position,
                struct light_source far *source)
{
    struct light_record far *second;
    struct light_record far *first;
    register unsigned int definition;

    definition = source->definition & 0x7fff;
    first = create_owned_light(
        position, light_definitions[definition].effect_kind, 0,
        (source->amount / 10 + 1) * 25, 0x3f0, 0x6c);
    first->active = 1;
    second = create_light_record(
        light_definitions[definition].effect_kind, 0,
        (source->amount / 10 + 1) * 25, 0x3ee, 0x6d);
    link_light_records(first, second);

    if (light_position_is_visible(position->row, position->column) != 0 &&
        actor_can_see_light(shared_light_state.current_actor,
                            position->row, position->column) != 0) {
        format_light_message(light_message_buffer, light_message_format,
                             light_definitions[definition].description);
        display_light_message(light_message_buffer);
    }

    apply_light_record(position, first);
    schedule_light(0, 0, 0, position, first,
                   light_definitions[definition].duration +
                       source->amount * 200,
                   0x92, 0);
    return 0;
}
