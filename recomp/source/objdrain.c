#include "qapi.h"
#include "records.h"
#include "gstate.h"
/* Spoiled-food drain on the square's occupant recovered from MAJIK.EXE. */

enum spoiled_food_drain_rule {
    QMAJIK_SPOILED_FOOD_DICE_BASE = 1,
    QMAJIK_SPOILED_FOOD_DICE_COUNT = 1,
    QMAJIK_SPOILED_FOOD_DICE_FACES = 10
};
extern unsigned char floor_list_table;
/* The creature list table at 0x40ace (the anchor public sits at 0x40aca). */
#define creature_lists \
    (*(qmajik_actor far * far * far *)(&floor_list_table + 4U))
#ifndef __clang__
extern int write_message_line();
#endif
#ifndef __clang__
extern int roll_dice_total(int count, int sides, int bonus);
#endif
#ifndef __clang__
extern void far *destroy_actor();
#endif
#ifndef __clang__
extern int apply_poison_damage();
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
char object_missing_message[] = "sd1";
char object_self_message[] = "you ate the spoiled food!";
char object_other_message[] = "it ate the spoiled food!";
#endif

/* Make whoever stands on the square eat the spoiled food: report it,
   drain d10 hit points (dying below zero), and poison the eater when the
   drain strength beats its level.  "sd1" is the debug marker for an
   empty square. */
int drain_positioned_actor(qmajik_item far *position,
                           qmajik_pool_record far *source)
{
    qmajik_actor far *actor;

    actor = creature_lists[
        shared_game_state.grid[position->row][position->column].creature];
    if (actor == 0) {
        write_message_line(object_missing_message);
        return 0;
    }
    if (shared_game_state.hero == actor)
        write_message_line(object_self_message);
    else
        write_message_line(object_other_message);

    actor->stats->hit_points -= roll_dice_total(
        QMAJIK_SPOILED_FOOD_DICE_BASE, QMAJIK_SPOILED_FOOD_DICE_COUNT,
        QMAJIK_SPOILED_FOOD_DICE_FACES);
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }
    if (source->magnitude > actor->level)
        apply_poison_damage(actor, source);
    return 0;
}
