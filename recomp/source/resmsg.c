#include "gstate.h"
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

#define shared_resistance_state \
    (*(struct resistance_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int total_actor_effect();
extern int write_message_line();
extern int strcpy();
extern char far *describe_related_owner();
extern int strcat();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern int actor_resists_effect(struct resistance_actor far *actor);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char resistance_message_buffer[157];
char resistance_prefix[] = "the ";
char resistance_ignore_self[] = "you ignore it";
char resistance_ignore_actor[] = " ignores the annoying sound";
char resistance_shudder_actor[] = " shudders and continues on";
char resistance_spell_self[] = "you resist the spell";
char resistance_spell_actor[] = " resists the spell";
#endif

int handle_resistance_message(struct resistance_actor far *actor,
                              char far *effect_message)
{
    if (total_actor_effect(actor, 0x41b, actor->status->power) > 13) {
        if (shared_resistance_state.current_actor == actor) {
            write_message_line(effect_message);
            write_message_line(resistance_ignore_self);
        } else {
            strcpy(resistance_message_buffer,
                                     resistance_prefix);
            strcat(resistance_message_buffer,
                                      describe_related_owner(actor));
            strcat(resistance_message_buffer,
                                      resistance_ignore_actor);
            write_message_line(resistance_message_buffer);
        }
        return 1;
    }

    write_message_line(effect_message);
    if (actor->state == 3) {
        strcpy(resistance_message_buffer,
                                 resistance_prefix);
        strcat(resistance_message_buffer,
                                  describe_related_owner(actor));
        strcat(resistance_message_buffer,
                                  resistance_shudder_actor);
        write_message_line(resistance_message_buffer);
        return 1;
    }

    if (actor->resistance > 6) {
        if (actor_resists_effect(actor) != 0) {
            if (shared_resistance_state.current_actor == actor) {
                write_message_line(resistance_spell_self);
            } else {
                strcpy(resistance_message_buffer,
                                         resistance_prefix);
                strcat(resistance_message_buffer,
                                          describe_related_owner(actor));
                strcat(resistance_message_buffer,
                                          resistance_spell_actor);
                write_message_line(resistance_message_buffer);
            }
            return 1;
        }
    }
    return 0;
}
