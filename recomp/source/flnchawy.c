#include "qapi.h"
#include "gstate.h"
/* Actor splash reaction recovered from MAJIK.EXE. */

#ifndef __clang__
extern int play_sound_effect();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *describe_related_owner();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern void apply_pool_immersion();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char flinch_message_buffer[157];
char flinch_message_prefix[] = "the ";
char flinch_message_self[] = "you are splashed!";
char flinch_message_suffix[] = " is splashed";
char flinch_message_blocked[] =
    "fortunately you can breathe water!";
#endif

/* Report the splash, then wound the actor with the source unless a
   water-breathing effect protects it. */
int process_flinch(qmajik_actor far *actor, void far *source)
{
    if (shared_game_state.hero == actor) {
        play_sound_effect(QMAJIK_SOUND_HISS_TIMED);
        write_message_line(flinch_message_self);
    } else {
        strcpy(flinch_message_buffer, flinch_message_prefix);
        strcat(flinch_message_buffer, describe_related_owner(actor));
        strcat(flinch_message_buffer, flinch_message_suffix);
        write_message_line(flinch_message_buffer);
    }

    if (find_record_by_kind(actor->effects,
                            QMAJIK_EFFECT_WATER_BREATHING) != 0) {
        if (shared_game_state.hero == actor)
            write_message_line(flinch_message_blocked);
    } else {
        apply_pool_immersion(actor, source);
    }
    return 0;
}
