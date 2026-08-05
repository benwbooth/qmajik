#include "qapi.h"
#include "gstate.h"
#include "legacyio.h"
#include "effects.h"
/* Focused-actor lingering-status message recovered from MAJIK.EXE. */

enum lingering_status_rule {
    LINGERING_STATUS_ROLL_FACES = 10,
    LINGERING_STATUS_MESSAGE_THRESHOLD = 6
};
extern unsigned char master_variant_table[];
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int update_actor_rest();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char message_buffer[536];
static char lingering_status_format[] = "you are still %s";
#endif

/* When the lingering effect belongs to the hero, say "you are still <x>"
   six times in ten, taking the status name from the 33-byte master
   variant table (+0x1b, the expiry text slot), then charge the rest. */
int report_lingering_status(qmajik_actor far *actor,
                            qmajik_effect_record far *effect)
{
    if (shared_game_state.hero == actor) {
        if (random_below(LINGERING_STATUS_ROLL_FACES) <
            LINGERING_STATUS_MESSAGE_THRESHOLD) {
            sprintf(
                message_buffer, lingering_status_format,
                *(char far * far *)(
                    master_variant_table +
                    (effect->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK) *
                        QMAJIK_ACTION_DEFINITION_BYTES +
                    QMAJIK_ACTION_GONE_TEXT_OFFSET));
            write_message_line(message_buffer);
        }
    }
    update_actor_rest(actor);
    return 1;
}
