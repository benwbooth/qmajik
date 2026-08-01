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

extern struct spell_definition far spell_definitions[];
extern struct spell_shared_state shared_spell_state;
extern int handle_spoken_command(struct spell_actor far *actor,
                                 char far *command);
extern void display_spell_message(char far *message);
extern void initialize_spell_actor(struct spell_actor far *actor, int mode);
extern int spell_actor_cost(struct spell_actor far *actor);
extern struct spell_record far *create_owned_spell(
    struct spell_actor far *actor, int kind, int zero, int amount,
    int linked_kind, int value);
extern void schedule_spell(int zero, struct spell_actor far *actor,
                           int first_zero, int second_zero,
                           struct spell_record far *spell, int delay,
                           int event_kind, int final_zero);
extern char far *spell_actor_name(struct spell_actor far *actor);
extern void format_spell_message(char far *buffer, char far *format, ...);

char spell_message_buffer[157];
char spell_command_die[] = "a command is spoken: DIE!";
char spell_command_give_up[] = "a command is spoken: GIVE UP!";
char spell_command_halt[] = "a command is spoken: HALT!";
char spell_interrupted_message[] = "the spellcast is interrupted";
char spell_player_format[] = "you feel %s";
char spell_actor_format[] = "the %s feels %s";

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
        display_spell_message(spell_interrupted_message);
        initialize_spell_actor(actor, 1);
        actor->action_cost += spell_actor_cost(actor);
    }

    definition = source->kind & 0x7fff;
    spell = create_owned_spell(actor, definition, 0, source->amount,
                               0x414, 0x8b);
    schedule_spell(0, actor, 0, 0, spell,
                   source->amount * spell_definitions[definition].duration +
                       10,
                   0x8e, 0);

    if (shared_spell_state.current_actor == actor) {
        format_spell_message(spell_message_buffer, spell_player_format,
                             spell_definitions[definition].description);
    } else {
        format_spell_message(spell_message_buffer, spell_actor_format,
                             spell_actor_name(actor),
                             spell_definitions[definition].description);
    }
    display_spell_message(spell_message_buffer);
    return 1;
}
