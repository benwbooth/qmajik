#include "qapi.h"
#include "gstate.h"
/* Fear application, resistance, and reduction recovered from MAJIK.EXE. */

typedef qmajik_effect_owner fear_owner;

/* Contextual name for the canonical fear effect. */
typedef qmajik_effect_record fear_record;

typedef qmajik_actor fear_actor;

enum fear_rule {
    FEAR_ROLL_FACES = 100,
    FEAR_DURATION_PER_POINT = 3,
    FEAR_FLEE_THRESHOLD = 75
};

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int count_effect_amount();
#endif
#ifndef __clang__
extern int random_below();
#endif
#ifndef __clang__
extern long find_visible_actor();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
#ifndef __clang__
extern void start_actor_fleeing();
#endif
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char no_fear_message[] = "you are not afraid";
static char less_fear_message[] = "you are less afraid";
static char player_subject[] = "you are";
static char other_subject[] = "it is";
static char resisted_running_message[] =
    " really scared, but resist running";
static char more_afraid_message[] = " more afraid";
static char courageous_message[] = "you feel courageous";
static char message_buffer[160];
#endif

/* Consume the item's amount against the owner's fear records,
   removing exhausted ones, and report whether any fear remains. */
int reduce_fear(fear_owner far *owner, fear_record far *item)
{
    fear_record far *record;
    int remaining = item->magnitude;

    record = find_record_by_kind(owner->effects, QMAJIK_EFFECT_FEAR);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->magnitude;
        if (remaining >= 0) {
            detach_and_free_effect(owner, record);
            record = find_record_by_kind(owner->effects, QMAJIK_EFFECT_FEAR);
        }
        else
            record->magnitude -= item->magnitude;
    }
    if (record == 0)
        write_message_line(no_fear_message);
    else
        write_message_line(less_fear_message);
    return 0;
}

/* Roll d100 + modifier against the actor's fear resistance (its resistance
   effect total plus its level); on success report the shrug when visible
   and return 1. */
int resist_fear(fear_actor far *actor, int modifier)
{
    register int resistance;

    resistance = count_effect_amount(actor, QMAJIK_EFFECT_FEAR_RESISTANCE);
    resistance += actor->level;
    if (random_below(FEAR_ROLL_FACES) + modifier < resistance) {
        if (shared_game_state.hero != actor &&
            find_visible_actor(shared_game_state.hero->row,
                              shared_game_state.hero->column,
                              actor->row, actor->column) == 0)
            return 1;

        if (shared_game_state.hero == actor)
            strcpy(message_buffer, player_subject);
        else
            strcpy(message_buffer, other_subject);
        strcat(message_buffer, resisted_running_message);
        write_message_line(message_buffer);
        return 1;
    }
    return 0;
}

/* Unless resisted, attach a fear record that expires after
   amount*3 turns, report it when visible, and once the
   fear total passes 75 start the actor fleeing unless it already runs
   flee action). */
int apply_fear(fear_actor far *actor,
               fear_record far *source)
{
    fear_record far *fear;
    register int total;

    if (resist_fear(actor, 0) == 0) {
        fear = prepend_effect_record(
            actor, QMAJIK_EFFECT_FEAR, 0, source->magnitude, 0, 0);
        create_event_record(0, actor, 0, 0, fear,
                            source->magnitude * FEAR_DURATION_PER_POINT,
                            QMAJIK_EFFECT_EXPIRY_CALLBACK, 0);

        if (shared_game_state.hero == actor ||
            find_visible_actor(shared_game_state.hero->row,
                              shared_game_state.hero->column,
                              actor->row, actor->column) != 0) {
            if (shared_game_state.hero == actor)
                strcpy(message_buffer, player_subject);
            else
                strcpy(message_buffer, other_subject);
            strcat(message_buffer, more_afraid_message);
            write_message_line(message_buffer);
        }

        total = count_effect_amount(actor, QMAJIK_EFFECT_FEAR);
        if (total > FEAR_FLEE_THRESHOLD) {
            if ((fear = find_record_by_kind(
                     actor->effects, QMAJIK_EFFECT_FLEE_ACTION)) == 0)
                start_actor_fleeing(actor, source);
        }
    } else if (shared_game_state.hero == actor) {
        write_message_line(courageous_message);
    }
    return 1;
}
