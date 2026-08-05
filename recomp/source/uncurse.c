#include "qapi.h"
#include "gstate.h"
/* Curse-removal resource update recovered from MAJIK.EXE. */

#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif

static char uncursed_message[] = "item is uncursed";
static char still_cursed_message[] = "item is still cursed";

/* Spend an uncurse of the source's magnitude against the curse-inversion
   records on the item's effect
   chain, detaching every curse the remaining power covers; the result
   is reported only when the acting creature is the hero. */
int remove_item_curse(qmajik_item far *cursed_item,
                      qmajik_effect_record far *source)
{
    qmajik_effect_record far *curse;
    int remaining = source->magnitude;

    curse = (qmajik_effect_record far *)find_record_by_kind(
        cursed_item->effects, QMAJIK_EFFECT_CURSE_INVERSION);
    while (curse != 0 && remaining > 0) {
        remaining = remaining - curse->magnitude;
        if (remaining >= 0) {
            detach_and_free_object_run(cursed_item, curse);
            curse = (qmajik_effect_record far *)find_record_by_kind(
                cursed_item->effects, QMAJIK_EFFECT_CURSE_INVERSION);
        }
    }
    if (shared_game_state.focus_actor == shared_game_state.hero) {
        if (curse == 0)
            write_message_line(uncursed_message);
        else
            write_message_line(still_cursed_message);
    }
    return 0;
}
