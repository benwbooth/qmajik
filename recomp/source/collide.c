#include "qconst.h"
/* Blast knock-back of a lying item recovered from MAJIK.EXE. */

/*
 * Partial item-family view of a pool record (recomp/NAMING.md): quality
 * at +0x0a, grade at +0x0c, the square it lies on at +0x0d/+0x0e, and the
 * flags word at +0x10 (0x80 = freed).
 */
struct collision_actor {
    struct collision_actor far *next;   /* +0x00 */
    struct collision_actor far *previous; /* +0x04 */
    int level;                          /* +0x08: the clamped level the factory fills */
    unsigned char quality;              /* +0x0a: absorbs the blast as durability here */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c: divides the throw (heavier flies less) */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    int flags;                          /* +0x10: 0x80 = freed record */
};

/* Partial pool-record view of the blast effect; +0x12 is its force. */
struct collision_source {
    struct collision_source far *next;  /* +0x00 */
    struct collision_source far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: the blast's force */
};

/* Partial pool-record view of the flight effect raised below. */
struct collision_effect {
    struct collision_effect far *next;  /* +0x00 */
    struct collision_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c: bit 1 set as it is attached */
};

#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int collision_underflow(struct collision_actor far *actor,
                               struct collision_source far *source);
#endif
extern void far * attach_item_effect();
extern unsigned char master_variant_table_end;
/* Where the current area effect was centred (master_variant_table_end+2368/2370,
   flat 0x4E431/0x4E433); things are flung directly away from it. */
#define blast_origin_row \
    (*(int far *)(&master_variant_table_end + 2368U))
#define blast_origin_column \
    (*(int far *)(&master_variant_table_end + 2370U))
extern int direction_from_delta();
extern int offset_position();
extern void far * make_record();
extern int insert_node_after();
extern int detach_object_chain();
extern int projectile_fly_to_target();

/* A blast reaches a lying item: its quality takes the force as durability
   damage (collision_underflow -- record destruction in this unit -- would
   finish it, though the unsigned byte keeps that guard from firing), then
   the item is flung away from the blast origin with momentum force*10/grade
   as a kind-0x0b flight effect with a kind-0x3f destination child, and
   projectile_fly_to_target runs the flight.  Answers 1 when nothing flew. */
int process_collision_effect(struct collision_actor far *actor,
                             struct collision_source far *source)
{
    int far *row_address;
    int far *column_address;
    int destination_row;
    int destination_column;
    struct collision_effect far *effect;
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
    /* kind 0x0b: the in-flight effect; its magnitude is the momentum */
    effect = attach_item_effect(
        actor, 0xb, 0,
        scaled_amount <= 0 ? 1 : scaled_amount, 0, 0);
    effect->flags |= 1;

    row_address = &destination_row;
    column_address = &destination_column;
    direction = direction_from_delta(
        actor->row - blast_origin_row,
        actor->column - blast_origin_column);
    offset_position(actor->row, actor->column,
                              row_address, column_address,
                              scaled_amount / 10, direction);
    /* kind 0x3f: flight destination, row<<8|column packed in the magnitude */
    marker = make_record(
        0x3f, 0, destination_row << 8 | destination_column, 0, 0);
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
