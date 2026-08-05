#include "qapi.h"
#include "gstate.h"
/* Small record-effect routines recovered from MAJIK.EXE. */

#ifndef __clang__
extern int write_message_line();
#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
char energies_swell_message[] = "your magical energies swell";
#endif
#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
char aura_fades_message[] = "the magical aura fades away";
#endif
#ifndef QMAJIK_EFFECTS_COMMON
#define QMAJIK_EFFECTS_COMMON

enum mana_restore_rule {
    MANA_RESTORE_SCALE = 30
};

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_PRIMARY
/* Restore mana: add a maximum-scaled share (magnitude/30) to the current
   mana, clamped at the ceiling, and tell the hero. */
int add_scaled_charge(qmajik_actor far *actor,
                      qmajik_pool_record far *effect)
{
    actor->stats->mana +=
        actor->stats->maximum_mana * effect->magnitude /
        MANA_RESTORE_SCALE;
    actor->stats->mana =
        actor->stats->mana > actor->stats->maximum_mana
            ? actor->stats->maximum_mana
            : actor->stats->mana;
    if (shared_game_state.hero == actor)
        write_message_line(energies_swell_message);
    return 0;
}
#endif

#ifndef __clang__
extern int detach_and_free_object_run();
#endif

#endif

#if !defined(QMAJIK_PART) || QMAJIK_PART == QMAJIK_PART_SECONDARY
/* Remove the first master-variant effect (kind bit 0x8000) whose
   magnitude is within the threshold, announcing the fading aura. */
int consume_eligible_effect(qmajik_pool_record far *owner,
                            qmajik_pool_record far *threshold)
{
    qmajik_pool_record far *effect;

    effect = owner->contents;
    while (effect != 0) {
        if ((effect->kind & QMAJIK_MASTER_VARIANT_MARK) != 0 &&
            effect->magnitude <= threshold->magnitude) {
            detach_and_free_object_run(owner, effect);
            write_message_line(aura_fades_message);
            break;
        }
        effect = effect->next;
    }
    return 1;
}
#endif
