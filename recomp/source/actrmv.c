#include "qapi.h"
#include "gstate.h"
/* Actor removal and relationship cleanup recovered from MAJIK.EXE. */

/* Contextual name for a canonical leader-bond effect. */
typedef qmajik_effect_record removal_record;

/* Head of the creature chain at game state +0x13f (catalog section 11). */
#define actor_list \
    (*(qmajik_actor far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_CREATURE_LIST_OFFSET))
#ifndef __clang__
extern int remove_actor_from_cell();
#endif
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#endif
#ifndef __clang__
extern int detach_and_free_effect();
#endif
#ifndef __clang__
extern int write_message_line(char far *message);
#endif
#ifndef __clang__
extern int remove_creature_at();
#endif

#ifdef QMAJIK_BESTIARY_DATA_OWNER
#define missing_owner_record ((char near *)&bestiary_data + 17365)
#else
static char missing_owner_record[] =
    "actor owner record missing during removal";
#endif

/* Releases a creature without a death: remove_actor_from_cell (bound to
   release_name_slots in the umbrella unit) frees its name slots, then
   every living creature clearing quarry links at it is unlinked, and each
   follower loses its leader link and the leader-bond effects (kinds 0x58,
   0x59, 0x81; a missing 0x58 is reported).  Finally its square is
   redrawn. */
int remove_parley_actor(qmajik_actor far *actor)
{
    qmajik_actor far *scan;
    removal_record far *record;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 0;

    remove_actor_from_cell(actor);
    scan = actor_list;
    while (scan != 0) {
        if (scan->quarry == actor)
            scan->quarry = 0;
        if (scan->leader == actor) {
            scan->leader = 0;
            record = find_record_by_kind(
                scan->effects, QMAJIK_EFFECT_FOLLOWER_POSITION);
            if (record != 0)
                detach_and_free_effect(scan, record);
            else
                write_message_line(missing_owner_record);
            record = find_record_by_kind(
                scan->effects, QMAJIK_EFFECT_FOLLOWER_DURATION);
            if (record != 0)
                detach_and_free_effect(scan, record);
            record = find_record_by_kind(
                scan->effects, QMAJIK_EFFECT_FOLLOWER_BOND);
            if (record != 0)
                detach_and_free_effect(scan, record);
        }
        scan = scan->next;
    }

    remove_creature_at(actor->row, actor->column);
    return 0;
}
