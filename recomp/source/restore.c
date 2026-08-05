#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Three-stage actor stat restoration recovered from MAJIK.EXE. */

enum restoration_rule {
    RESTORATION_BASE_POINTS = 1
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

#ifndef QMAJIK_NATIVE_DATA_STAT
char restore_first_message[] = "you are faster";
char restore_second_message[] = "you are stronger";
char restore_third_message[] = "you are nimbler";
#endif

/* Spend amount/10 + 1 points of restoration: first strip any stat-drain
   effect, then lower the pace byte toward the working pace (faster),
   raise base strength toward its working copy (stronger), and raise base
   agility toward its working copy (nimbler), telling the hero each step. */
int restore_actor_resources(qmajik_actor far *actor,
                            qmajik_pool_record far *source)
{
    void far *effect;
    register int remaining;

    if ((effect = find_record_by_kind(actor->effects,
                                      QMAJIK_EFFECT_STAT_DRAIN)) != 0)
        detach_and_free_effect(actor, effect);

    remaining = source->magnitude / QMAJIK_DRAIN_MAGNITUDE_DIVISOR +
                RESTORATION_BASE_POINTS;
    while (remaining != 0 &&
           actor->stats->pace > actor->stats->working_pace) {
        actor->stats->pace--;
        remaining--;
        if (shared_game_state.hero == actor)
            write_message_line(restore_first_message);
    }

    while (remaining != 0 &&
           actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX] <
               actor->stats->working_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]) {
        actor->stats->base_stats[QMAJIK_STRENGTH_BASE_STAT_INDEX]++;
        remaining--;
        if (shared_game_state.hero == actor)
            write_message_line(restore_second_message);
    }

    while (remaining != 0 &&
           actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX] <
               actor->stats->working_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]) {
        actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]++;
        remaining--;
        if (shared_game_state.hero == actor)
            write_message_line(restore_third_message);
    }
    return 0;
}
