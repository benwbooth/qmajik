#include "qapi.h"
#include "gstate.h"
/* Timed creature blessing construction recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_effect_record far *create_blessing_effect(
    qmajik_effect_kind kind, int strength, int magnitude,
    qmajik_effect_tag tag, qmajik_effect_handler handler);
#endif
#ifndef __clang__
extern void link_blessing_effects(qmajik_effect_record far *preceding,
                                  qmajik_effect_record far *following);
#endif
#ifndef __clang__
extern void blink_blessing_position(unsigned char glyph,
                                    int row, int column);
#endif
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

#ifndef QMAJIK_NATIVE_DATA_STAT
char blessing_message_buffer[QMAJIK_STATUS_MESSAGE_BUFFER_BYTES];
char blessing_actor_prefix[] = "the ";
char blessing_player_message[] = "you are blessed";
char blessing_actor_suffix[] = " is blessed";
#endif

/* Attach the blessing's to-hit bonus, full-strength secondary bonus, and
   timed marker; schedule expiry, blink '+' over the creature, and report
   who was blessed. */
int apply_blessing(qmajik_actor far *recipient,
                   qmajik_effect_record far *source_effect)
{
    qmajik_effect_record far *secondary_bonus;
    qmajik_effect_record far *to_hit_bonus;
    qmajik_effect_record far *expiry_marker;

    to_hit_bonus = prepend_effect_record(
        recipient, QMAJIK_EFFECT_ACTOR_BLESSING, 0,
        source_effect->magnitude / QMAJIK_BLESSING_AMOUNT_DIVISOR +
            QMAJIK_BLESSING_BASE_BONUS,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    to_hit_bonus->flags = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, recipient, 0, 0, to_hit_bonus,
                       source_effect->magnitude *
                           QMAJIK_BLESSING_TURNS_PER_AMOUNT +
                           QMAJIK_BLESSING_BASE_TURNS,
                       QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    secondary_bonus = create_blessing_effect(
        QMAJIK_EFFECT_ACTOR_BLESSING, 0, source_effect->magnitude,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_NONE);
    secondary_bonus->flags = QMAJIK_RECORD_RUN_CONTINUES;
    link_blessing_effects(to_hit_bonus, secondary_bonus);

    expiry_marker = create_blessing_effect(
        QMAJIK_EFFECT_TIMED_HERO_MARKER, 0,
        QMAJIK_BLESSING_MARKER_MAGNITUDE,
        QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
    link_blessing_effects(secondary_bonus, expiry_marker);
    blink_blessing_position(QMAJIK_PLUS_GLYPH,
                            recipient->row, recipient->column);

    if (shared_game_state.hero == recipient) {
        write_message_line(blessing_player_message);
    } else {
        strcpy(blessing_message_buffer, blessing_actor_prefix);
        strcat(blessing_message_buffer,
               describe_related_owner(recipient));
        strcat(blessing_message_buffer, blessing_actor_suffix);
        write_message_line(blessing_message_buffer);
    }
    return 1;
}
