/* Actor resistance and audible-effect feedback recovered from MAJIK.EXE. */

struct resistance_status {
    char unused_00[9];
    unsigned char power;
};

struct resistance_actor {
    char unused_00[0x14];
    struct resistance_status far *status;
    char unused_18[0x0f];
    unsigned char state;
    unsigned char resistance;
};

struct resistance_shared_state {
    char unused_0000[0x143];
    struct resistance_actor far *current_actor;
};

extern struct resistance_shared_state shared_resistance_state;
extern int resistance_threshold(struct resistance_actor far *actor,
                                int kind, int power);
extern void display_resistance_message(char far *message);
extern void start_resistance_message(char far *buffer, char far *fragment);
extern char far *resistance_actor_name(struct resistance_actor far *actor);
extern void append_resistance_message(char far *buffer, char far *fragment);
extern int actor_resists_effect(struct resistance_actor far *actor);

char resistance_message_buffer[157];
char resistance_prefix[] = "the ";
char resistance_ignore_self[] = "you ignore it";
char resistance_ignore_actor[] = " ignores the annoying sound";
char resistance_shudder_actor[] = " shudders and continues on";
char resistance_spell_self[] = "you resist the spell";
char resistance_spell_actor[] = " resists the spell";

int handle_resistance_message(struct resistance_actor far *actor,
                              char far *effect_message)
{
    if (resistance_threshold(actor, 0x41b, actor->status->power) > 13) {
        if (shared_resistance_state.current_actor == actor) {
            display_resistance_message(effect_message);
            display_resistance_message(resistance_ignore_self);
        } else {
            start_resistance_message(resistance_message_buffer,
                                     resistance_prefix);
            append_resistance_message(resistance_message_buffer,
                                      resistance_actor_name(actor));
            append_resistance_message(resistance_message_buffer,
                                      resistance_ignore_actor);
            display_resistance_message(resistance_message_buffer);
        }
        return 1;
    }

    display_resistance_message(effect_message);
    if (actor->state == 3) {
        start_resistance_message(resistance_message_buffer,
                                 resistance_prefix);
        append_resistance_message(resistance_message_buffer,
                                  resistance_actor_name(actor));
        append_resistance_message(resistance_message_buffer,
                                  resistance_shudder_actor);
        display_resistance_message(resistance_message_buffer);
        return 1;
    }

    if (actor->resistance > 6) {
        if (actor_resists_effect(actor) != 0) {
            if (shared_resistance_state.current_actor == actor) {
                display_resistance_message(resistance_spell_self);
            } else {
                start_resistance_message(resistance_message_buffer,
                                         resistance_prefix);
                append_resistance_message(resistance_message_buffer,
                                          resistance_actor_name(actor));
                append_resistance_message(resistance_message_buffer,
                                          resistance_spell_actor);
                display_resistance_message(resistance_message_buffer);
            }
            return 1;
        }
    }
    return 0;
}
