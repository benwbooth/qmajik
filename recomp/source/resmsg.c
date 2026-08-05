#include "qapi.h"
#include "gstate.h"
/* Actor resistance and audible-effect feedback recovered from MAJIK.EXE. */

typedef qmajik_actor resistance_actor;

#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern int actor_resists_effect(resistance_actor far *actor);
#endif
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

/* Deliver an audible effect's message and decide whether it is shrugged
   off: a 0x41b effect total past 13 ignores it outright; creature kind 3
   shudders and continues; an actor past level 6 may pass the full resist
   roll.  Returns 1 when the effect was resisted. */
int handle_resistance_message(resistance_actor far *actor,
                              char far *effect_message)
{
    if (total_actor_effect(
            actor, QMAJIK_TAG_INTELLIGENCE,
            actor->stats->base_stats[QMAJIK_INTELLIGENCE_BASE_STAT_INDEX]) > 13) {
        if (shared_game_state.hero == actor) {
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
    if (actor->kind_index == 3) {
        strcpy(resistance_message_buffer,
                                 resistance_prefix);
        strcat(resistance_message_buffer,
                                  describe_related_owner(actor));
        strcat(resistance_message_buffer,
                                  resistance_shudder_actor);
        write_message_line(resistance_message_buffer);
        return 1;
    }

    if (actor->level > 6) {
        if (actor_resists_effect(actor) != 0) {
            if (shared_game_state.hero == actor) {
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
