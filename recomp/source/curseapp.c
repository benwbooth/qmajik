#include "qapi.h"
#include "gstate.h"
/* Actor curse-effect application recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); only the square
   it stands on is read here. */
typedef qmajik_actor curseapp_actor;

/* Effect record whose magnitude carries the curse strength. */
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern qmajik_effect_record far *create_curseapp_record(
    qmajik_effect_kind kind, int strength, int magnitude,
    qmajik_effect_tag tag, qmajik_effect_handler handler);
#endif
#ifndef __clang__
extern void link_curseapp_records(qmajik_effect_record far *record,
                                  qmajik_effect_record far *following);
#endif
#ifndef __clang__
extern void mark_curseapp_position(unsigned char glyph, int row, int column);
#endif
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
extern int write_message_line();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char curseapp_message_buffer[157];
char curseapp_prefix[] = "the ";
char curseapp_player_message[] = "you are cursed";
char curseapp_suffix[] = " is cursed";
#endif

/* Curse the actor: attach a kind-0x80 effect chain to it - a to-hit
   penalty (tag 0x408, -(amount/5 + 1)), a second -amount piece on tag
   0x40b, and a timed hero marker (kind 0x49) - schedule its expiry
   (amount*20 + 30 turns, event kind 0x8e), blink 'p' over its square,
   and report who was cursed. */
int apply_actor_curse(curseapp_actor far *actor,
                      qmajik_effect_record far *source)
{
    qmajik_effect_record far *secondary_penalty;
    qmajik_effect_record far *primary_penalty;
    qmajik_effect_record far *timed_marker;

    primary_penalty = prepend_effect_record(
        actor, QMAJIK_EFFECT_ACTOR_CURSE, 0,
        (source->magnitude / QMAJIK_CURSE_AMOUNT_DIVISOR +
         QMAJIK_CURSE_BASE_PENALTY) * -1,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    primary_penalty->flags = QMAJIK_RECORD_RUN_CONTINUES;
    create_event_record(0, actor, 0, 0, primary_penalty,
                      source->magnitude * QMAJIK_CURSE_TURNS_PER_AMOUNT +
                          QMAJIK_CURSE_BASE_TURNS,
                      QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    secondary_penalty = create_curseapp_record(
        QMAJIK_EFFECT_ACTOR_CURSE, 0, source->magnitude * -1,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_NONE);
    secondary_penalty->flags = QMAJIK_RECORD_RUN_CONTINUES;
    link_curseapp_records(primary_penalty, secondary_penalty);
    timed_marker = create_curseapp_record(
        QMAJIK_EFFECT_TIMED_HERO_MARKER, 0,
        QMAJIK_CURSE_MARKER_MAGNITUDE,
        QMAJIK_TAG_NONE, QMAJIK_HANDLER_NONE);
    link_curseapp_records(secondary_penalty, timed_marker);
    mark_curseapp_position(QMAJIK_CURSE_GLYPH,
                           actor->row, actor->column);

    if (shared_game_state.hero == actor) {
        write_message_line(curseapp_player_message);
    } else {
        strcpy(curseapp_message_buffer, curseapp_prefix);
        strcat(curseapp_message_buffer,
                                describe_related_owner(actor));
        strcat(curseapp_message_buffer, curseapp_suffix);
        write_message_line(curseapp_message_buffer);
    }
    return 1;
}
