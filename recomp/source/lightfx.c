#include "gstate.h"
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

extern unsigned char type_data_tail;
#define light_definitions \
    ((struct light_definition far *)(&type_data_tail - 4257U))
#define shared_light_state \
    (*(struct light_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern void far *add_actor_record();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern struct light_record far *create_light_record(
    int kind, int zero, int amount, int linked_kind, int value);
extern void link_light_records(struct light_record far *first,
                               struct light_record far *second);
#endif
extern int position_is_in_view(int row, int column);
extern int path_reaches_coordinate();
extern int sprintf();
extern int write_message_line();
extern void apply_effect_at_compact_position(struct light_position far *position,
                               struct light_record far *record);
extern int create_event_record();

#ifndef QMAJIK_NATIVE_DATA_STAT
char light_message_buffer[157];
char light_message_format[] = "you see the light %s";
#endif

int apply_light(struct light_position far *position,
                struct light_source far *source)
{
    struct light_record far *second;
    struct light_record far *first;
    register unsigned int definition;

    definition = source->definition & 0x7fff;
    first = add_actor_record(
        position, light_definitions[definition].effect_kind, 0,
        (source->amount / 10 + 1) * 25, 0x3f0, 0x6c);
    first->active = 1;
    second = create_light_record(
        light_definitions[definition].effect_kind, 0,
        (source->amount / 10 + 1) * 25, 0x3ee, 0x6d);
    link_light_records(first, second);

    if (position_is_in_view(position->row, position->column) != 0 &&
        path_reaches_coordinate(shared_light_state.current_actor,
                            position->row, position->column) != 0) {
        sprintf(light_message_buffer, light_message_format,
                             light_definitions[definition].description);
        write_message_line(light_message_buffer);
    }

    apply_effect_at_compact_position(position, first);
    create_event_record(0, 0, 0, position, first,
                   light_definitions[definition].duration +
                       source->amount * 200,
                   0x92, 0);
    return 0;
}
