#include "gstate.h"
/* Definition-driven spell effect and feedback recovered from MAJIK.EXE. */

struct spell_actor {
    char unused_00[0x24];
    int action_cost;
    char unused_26[7];
    unsigned char flags;
};

struct spell_source {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
};

struct spell_definition {
    char unused_00[0x19];
    int duration;
    char far *description;
    char unused_1f[2];
};

struct spell_record {
    char unused_00[2];
};

struct spell_shared_state {
    char unused_0000[0x143];
    struct spell_actor far *current_actor;
};

extern unsigned char type_data_tail;
#define spell_definitions \
    ((struct spell_definition far *)(&type_data_tail - 4257U))
#define shared_spell_state \
    (*(struct spell_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern int handle_spoken_command(struct spell_actor far *actor,
                                 char far *command);
#endif
extern int write_message_line();
extern int select_record_mode();
extern int actor_minimum_value();
extern void far *create_at_head_8();
extern int create_event_record();
extern char far *describe_related_owner();
extern int sprintf();

#ifndef QMAJIK_NATIVE_DATA_STAT
char spell_message_buffer[157];
char spell_command_die[] = "a command is spoken: DIE!";
char spell_command_give_up[] = "a command is spoken: GIVE UP!";
char spell_command_halt[] = "a command is spoken: HALT!";
char spell_interrupted_message[] = "the spellcast is interrupted";
char spell_player_format[] = "you feel %s";
char spell_actor_format[] = "the %s feels %s";
#endif

int apply_definition_spell(struct spell_actor far *actor,
                           struct spell_source far *source)
{
    struct spell_record far *spell;
    register unsigned int definition;

    switch (source->kind) {
    case 0x8008:
        if (handle_spoken_command(actor, spell_command_die) == 1)
            return 1;
        break;
    case 0x800a:
        if (handle_spoken_command(actor, spell_command_give_up) == 1)
            return 1;
        break;
    case 0x8009:
        if (handle_spoken_command(actor, spell_command_halt) == 1)
            return 1;
        break;
    }

    if ((actor->flags & 4) != 0) {
        write_message_line(spell_interrupted_message);
        select_record_mode(actor, 1);
        actor->action_cost += actor_minimum_value(actor);
    }

    definition = source->kind & 0x7fff;
    spell = create_at_head_8(actor, definition, 0, source->amount,
                               0x414, 0x8b);
    create_event_record(0, actor, 0, 0, spell,
                   source->amount * spell_definitions[definition].duration +
                       10,
                   0x8e, 0);

    if (shared_spell_state.current_actor == actor) {
        sprintf(spell_message_buffer, spell_player_format,
                             spell_definitions[definition].description);
    } else {
        sprintf(spell_message_buffer, spell_actor_format,
                             describe_related_owner(actor),
                             spell_definitions[definition].description);
    }
    write_message_line(spell_message_buffer);
    return 1;
}
