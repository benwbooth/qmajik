/* Tag-matched effect total with handler dispatch recovered from MAJIK.EXE. */

/*
 * Partial pool-record view of one effect.  This walk matches on the TAG
 * word at +0x0e (unlike count_effect_amount, which matches the kind at
 * +0x08); a non-zero handler replaces the running total, a zero handler
 * adds the magnitude.
 */
struct effect_record {
    struct effect_record far *next;     /* +0x00 */
    struct effect_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    int handler;                        /* +0x0a: handler-table index; 0 = plain add */
    unsigned int flags;                 /* +0x0c */
    int tag;                            /* +0x0e: the identifier matched here */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: added when there is no handler */
};

/* Partial item-family view of an equipped record (recomp/NAMING.md). */
struct carried_item {
    struct carried_item far *next;      /* +0x00: rest of the slot's chain */
    struct carried_item far *previous;  /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    int flags;                          /* +0x10 */
    unsigned char kind;                 /* +0x12 */
    unsigned char item_class;           /* +0x13 */
    struct effect_record far *effects;  /* +0x14: the item's effect chain */
};

/* Partial creature-record view: effect chain and equipment slots. */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    struct effect_record far *effects;  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    void far *inventory;                /* +0x18 */
    struct carried_item far * far *carried_slots; /* +0x1c: sixteen slot pointers */
};

typedef int (far *effect_handler)(struct actor_record far *actor,
                                  struct effect_record far *effect,
                                  int value);

extern unsigned char master_variant_table_end;
/* The handler table at flat 0x4E121 (master_variant_table_end sits at 0x4DAF1, the
   end of the 33-byte-stride master variant table), four bytes a slot. */
#define effect_handlers \
    ((effect_handler far *)(&master_variant_table_end + 1584U))

/* Total the effects of one tag on top of a starting value, over the
   creature's own chain and its sixteen equipment slots (lockstep-verified
   as total_effects, MAJIK+0x2DFF6).  An effect with a handler REPLACES the
   running total with the handler's answer; one without adds its magnitude.
   Armour effects (tag 0x40a) skip the two hand slots; a two-handed weapon
   (same record in slots 0 and 1) is counted once for to-hit/damage (tags
   0x408/0x409).  Every answer but pace (0x418) and damage is floored at 3. */
int total_actor_effect(struct actor_record far *actor, int kind, int value)
{
    int slot_index;
    int duplicate_first_slot;
    struct carried_item far *item;
    struct carried_item far * far *slot;
    struct effect_record far *effect;
    register int result;
    register int selected_tag;

    result = value;
    selected_tag = kind;

    effect = actor->effects;
    while (effect != 0) {
        if (effect->tag == selected_tag) {
            if (effect->handler != 0)
                result = effect_handlers[effect->handler](actor, effect,
                                                          result);
            else
                result += effect->magnitude;
        }
        effect = effect->next;
    }

    if (actor->carried_slots != 0 && actor->carried_slots[0] != 0 &&
        actor->carried_slots[0] == actor->carried_slots[1] &&
        (selected_tag == 0x409 || selected_tag == 0x408))
        duplicate_first_slot = 1;
    else
        duplicate_first_slot = 0;

    if (actor->carried_slots != 0) {
        slot = actor->carried_slots;
        for (slot_index = 0; slot_index < 16; slot_index++) {
            if ((selected_tag != 0x40a || slot_index >= 2) &&
                (!duplicate_first_slot || slot_index != 1)) {
                item = *slot;
                while (item != 0) {
                    effect = item->effects;
                    while (effect != 0) {
                        if (effect->tag == selected_tag) {
                            if (effect->handler != 0)
                                result = effect_handlers[effect->handler](
                                    actor, effect, result);
                            else
                                result += effect->magnitude;
                        }
                        effect = effect->next;
                    }
                    item = item->next;
                }
            }
            slot++;
        }
    }

    if (result < 3 && selected_tag != 0x418 && selected_tag != 0x409)
        result = 3;
    return result;
}
