#include "qapi.h"
#include "gstate.h"
/* Paired scaled light-drop wrappers recovered from MAJIK.EXE. */

/* Contextual name for the canonical light effect. */
typedef qmajik_effect_record light_amount_record;

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
#define shared_actor_state \
    (*(qmajik_game_state_record far *)QMAJIK_GAME_DATA_BASE)
#ifndef __clang__
extern void far *manufacture_item(int item_class, int kind,
                                  int variant_index, int level,
                                  int enchantment_index,
                                  int property_group);
#endif
#ifndef __clang__
extern int place_on_map();
#endif
#ifndef __clang__
extern int apply_light();
#endif

/* Drop a factory-made light-bearing object (class 9, kind 2) on the
   square and run the light applier over it; when the acting record is
   not the hero the amount is applied tenfold (scaled up, then back
   down).  The original carries two byte-identical copies of this
   routine. */
int apply_scaled_effect_one(light_amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = manufacture_item(9, 2, 0, 1, -1, -1);
    place_on_map(row, column, record);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude *= 10;
    apply_light(record, source);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude /= 10;
    return 1;
}

/* Byte-identical twin of apply_scaled_effect_one. */
int apply_scaled_effect_two(light_amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = manufacture_item(9, 2, 0, 1, -1, -1);
    place_on_map(row, column, record);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude *= 10;
    apply_light(record, source);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->magnitude /= 10;
    return 1;
}
