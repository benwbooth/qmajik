#include "qconst.h"
/* Touch-effect record construction recovered from MAJIK.EXE. */

/*
 * Effect-record view of the generic pool record header (NAMING.md):
 * kind +0x08, handler +0x0a, flags +0x0c, tag +0x0e, strength +0x10,
 * magnitude +0x12.
 */
typedef struct touch_effect_record {
    struct touch_effect_record far *next;
    struct touch_effect_record far *previous;
    qmajik_effect_kind kind;
    qmajik_effect_handler handler;
    int flags;
    qmajik_effect_tag tag;
    int strength;
    int magnitude;
} touch_effect_record;

/* Creature record view (49 bytes, catalog 3); only the square matters here. */
typedef struct touch_creature {
    struct touch_creature far *next;
    struct touch_creature far *previous;
    void far *effects;          /* +0x08 the creature's effect chain */
    void far *owner;            /* +0x0c the creature it is tamed to */
    void far *quarry;           /* +0x10 what it has fixed on */
    void far *stats;            /* +0x14 twenty-eight-byte stats block */
    void far *inventory;  /* +0x18 carried-item chain */
    void far *slots;            /* +0x1c sixteen equipment-slot pointers */
    int allocator_cleared_words[QMAJIK_ALLOCATOR_CLEARED_WORDS];  /* +0x20 allocator-cleared words; no gameplay reader recovered */
    int stored_moves;           /* +0x24 banked turn credit / action cost */
    unsigned char variant;      /* +0x26 variant template index */
    unsigned char kind_index;   /* +0x27 creature-kind index */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;          /* +0x2b the square it stands on */
    unsigned char column;       /* +0x2c */
} touch_creature;

/* The effect that carries the touch: its magnitude is read as a level. */
typedef struct touch_source_effect {
    struct touch_source_effect far *next;
    struct touch_source_effect far *previous;
    qmajik_effect_kind kind;
    qmajik_effect_handler handler;
    int flags;
    qmajik_effect_tag tag;
    int strength;
    int level;                  /* +0x12 magnitude, read as the touch level */
} touch_source_effect;

extern void far *prepend_effect_record();
extern void far *make_record();
extern int insert_node_after();
extern int create_event_record();
extern int blink_map_position(unsigned char glyph, int row, int column);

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
        actor, QMAJIK_EFFECT_CREATURE_TOUCH, 0, source->level,
        QMAJIK_TAG_TOUCH_PRIMARY, QMAJIK_HANDLER_TOUCH_EXPIRY);
    primary->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        QMAJIK_TOUCH_SECONDARY_MAGNITUDE,
        QMAJIK_TAG_TOUCH_SECONDARY, QMAJIK_HANDLER_TOUCH_SECONDARY);
    insert_node_after(primary, child);

    create_event_record(0, actor, (void far *)0, primary,
                        source->level * QMAJIK_TOUCH_DURATION_PER_LEVEL,
                        QMAJIK_HANDLER_TOUCH_EXPIRY, 0);

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        QMAJIK_TOUCH_RESISTANCE_MAGNITUDE,
        QMAJIK_TAG_TOUCH_RESISTANCE, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);
    child->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0, source->level,
        QMAJIK_TAG_TO_HIT_BONUS, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);
    child->flags = QMAJIK_RECORD_RUN_CONTINUES;

    child = (touch_effect_record far *)make_record(
        QMAJIK_EFFECT_CREATURE_TOUCH, 0,
        source->level / QMAJIK_TOUCH_DAMAGE_DIVISOR +
            QMAJIK_TOUCH_BASE_DAMAGE,
        QMAJIK_TAG_DAMAGE_BONUS, QMAJIK_HANDLER_NONE);
    insert_node_after(primary, child);

    blink_map_position(QMAJIK_PLUS_GLYPH, actor->row, actor->column);
    return 0;
}
