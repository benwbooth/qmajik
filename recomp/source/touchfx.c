#include "qapi.h"
#include "actors.h"
/* Touch-effect record construction recovered from MAJIK.EXE. */

/*
 * Effect-record view of the generic pool record header (NAMING.md):
 * kind +0x08, handler +0x0a, flags +0x0c, tag +0x0e, strength +0x10,
 * magnitude +0x12.
 */
typedef qmajik_effect_record touch_effect_record;

/* Creature record view (49 bytes, catalog 3); only the square matters here. */
typedef qmajik_actor touch_creature;

/* The effect that carries the touch: its magnitude is read as a level. */
typedef qmajik_effect_record touch_source_effect;

#ifndef __clang__
extern void far *prepend_effect_record();
#endif
#ifndef __clang__
extern void far *make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int create_event_record();
#endif
#ifndef __clang__
extern int blink_map_position(unsigned char glyph, int row, int column);
#endif

/* Attach the kind-0xa5 touch-effect chain to a creature: a lead record
   (tag 0x405, magnitude = level), companions for tags 0x40b, 0x40e,
   0x408 (the to-hit trait) and 0x409 (the damage trait, catalog 8), an
   expiry event through handler 0x8e after level*10 turns, and a '+'
   blink on the creature's square. Creator arguments run (owner,) kind,
   strength, magnitude, tag, handler. */
int create_actor_touch_effect(touch_creature far *actor,
                              touch_source_effect far *source)
{
    touch_effect_record far *child;
    touch_effect_record far *primary;

    primary = (touch_effect_record far *)prepend_effect_record(
        actor, QMAJIK_EFFECT_CREATURE_TOUCH, 0, source->magnitude,
        QMAJIK_TAG_TOUCH_PRIMARY, QMAJIK_HANDLER_TOUCH_EXPIRY);
    primary->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        QMAJIK_TOUCH_SECONDARY_MAGNITUDE,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_TOUCH_SECONDARY);
    insert_node_after(primary, child);

    create_event_record(0, actor, (void far *)0, primary,
                        source->magnitude * QMAJIK_TOUCH_DURATION_PER_LEVEL,
                        QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        QMAJIK_TOUCH_RESISTANCE_MAGNITUDE,
        QMAJIK_TAG_TOUCH_RESISTANCE, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);
    child->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0, source->magnitude,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);
    child->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        source->magnitude / QMAJIK_TOUCH_DAMAGE_DIVISOR +
            QMAJIK_TOUCH_BASE_DAMAGE,
        QMAJIK_TAG_DAMAGE_BONUS, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);

    blink_map_position(QMAJIK_PLUS_GLYPH, actor->row, actor->column);
    return 0;
}
