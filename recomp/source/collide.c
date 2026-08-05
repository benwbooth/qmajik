#include "qapi.h"
#include "items.h"
/* Blast knock-back of a lying item recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md): quality
 * at +0x0a, grade at +0x0c, the square it lies on at +0x0d/+0x0e, and the
 * flags word at +0x10 (0x80 = freed).
 */
typedef qmajik_item collision_item;

/* Contextual name for the canonical blast effect. */
typedef qmajik_effect_record collision_source;

typedef qmajik_effect_record collision_effect;

#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
#ifndef __clang__
extern int collision_underflow(collision_item far *actor,
                               collision_source far *source);
#endif
#endif
#ifndef __clang__
extern void far * attach_item_effect();
#endif
extern unsigned char master_variant_table_end;
/* Where the current area effect was centred (master_variant_table_end+2368/2370,
   flat 0x4E431/0x4E433); things are flung directly away from it. */
#define blast_origin_row \
    (*(int far *)(&master_variant_table_end + 2368U))
#define blast_origin_column \
    (*(int far *)(&master_variant_table_end + 2370U))
#ifndef __clang__
extern int direction_from_delta();
#endif
#ifndef __clang__
extern int offset_position();
#endif
#ifndef __clang__
extern void far * make_record();
#endif
#ifndef __clang__
extern int insert_node_after();
#endif
#ifndef __clang__
extern int detach_object_chain();
#endif
#ifndef __clang__
extern int projectile_fly_to_target();
#endif

/* A blast reaches a lying item: its quality takes the force as durability
   damage (collision_underflow -- record destruction in this unit -- would
   finish it, though the unsigned byte keeps that guard from firing), then
   the item is flung away from the blast origin with momentum force*10/grade
   as a flight effect with a destination child, and
   projectile_fly_to_target runs the flight.  Answers 1 when nothing flew. */
int process_collision_effect(collision_item far *actor,
                             collision_source far *source)
{
    int far *row_address;
    int far *column_address;
    int destination_row;
    int destination_column;
    collision_effect far *effect;
    void far *marker;
    int damage;
    int direction;
    register int scaled_amount;
    register int divisor;

    if (actor->flags == QMAJIK_RECORD_FREED || source->flags == QMAJIK_RECORD_FREED)
        return 1;

    damage = source->magnitude;
    actor->quality -= (unsigned char)damage;
    if (actor->quality < 0) {
        collision_underflow(actor, source);
        return 1;
    }

    divisor = actor->grade;
    if (divisor <= 0)
        divisor = 10;
    scaled_amount = source->magnitude * 10 / divisor;
    effect = attach_item_effect(
        actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
        scaled_amount <= 0 ? 1 : scaled_amount, 0, 0);
    effect->flags |= QMAJIK_RECORD_RUN_CONTINUES;

    row_address = &destination_row;
    column_address = &destination_column;
    direction = direction_from_delta(
        actor->row - blast_origin_row,
        actor->column - blast_origin_column);
    offset_position(actor->row, actor->column,
                              row_address, column_address,
                              scaled_amount / 10, direction);
    /* The destination magnitude packs row<<8|column. */
    marker = make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        destination_row << QMAJIK_FLIGHT_TARGET_ROW_SHIFT |
            destination_column,
        0, 0);
    insert_node_after(effect, marker);

    /* hold the position across the detach, which clears it */
    destination_row = actor->row;
    destination_column = actor->column;
    detach_object_chain(actor);
    actor->row = destination_row;
    actor->column = destination_column;
    projectile_fly_to_target(actor, effect);
    return 0;
}
