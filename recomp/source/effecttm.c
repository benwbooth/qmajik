#include "qapi.h"
#include "gstate.h"
#include "effects.h"
/* Timed-effect countdown recovered from MAJIK.EXE. */

/* Game-state block view; only the hero pointer is used. */
#define actor_state_record \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];
#ifndef QMAJIK_MESSAGE_BUFFER_DECLARED
extern char far message_buffer[];
#endif

static char no_longer_message[] = "you are no longer as ";

/* Count a timed effect down by the given amount.  While it still runs
   on the hero and its companion record is a hero effect (kind 0x49),
   reprint the fading condition from the master variant table (+0x1b of
   the 33-byte entry); at exactly zero remove the effect.  Freed records
   (flags 0x80) and gone actors are skipped. */
int update_timed_effect(qmajik_actor far *actor,
                        qmajik_pool_record far *effect, int amount)
{
    qmajik_pool_record far *companion;

    if (effect->flags != QMAJIK_RECORD_FREED) {
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0) {
            effect->magnitude -= amount;
            if (effect->magnitude != 0 &&
                actor_state_record.hero == actor) {
                if ((companion = effect->next) != 0 &&
                    companion->kind == QMAJIK_EFFECT_TIMED_HERO_MARKER) {
                    strcpy(message_buffer, no_longer_message);
                    strcat(
                        message_buffer,
                        *(char far * far *)(
                            master_variant_table +
                            companion->magnitude *
                                QMAJIK_ACTION_DEFINITION_BYTES +
                            QMAJIK_ACTION_GONE_TEXT_OFFSET));
                    write_message_line(message_buffer);
                }
            }
            if (effect->magnitude == 0)
                detach_and_free_effect(actor, effect);
        }
    }
    return 1;
}

#undef actor_state_record
