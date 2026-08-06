#include "qapi.h"
#include "gstate.h"
#include "statdata.h"
/* Actor splash reaction recovered from MAJIK.EXE. */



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
