/* Actor inventory-value accumulation recovered from MAJIK.EXE. */

/* Item record (recomp/NAMING.md item family). The effect chain pointer
   at +0x14 is viewed as two words so the unprototyped find call can take
   it as a far pointer argument. */
struct item_node {
    struct item_node far *next;
    struct item_node far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c: the per-piece weight the total multiplies */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    int effects_offset;         /* +0x14: low word of the effect-chain pointer */
    int effects_segment;        /* +0x16: high word of the effect-chain pointer */
};

/* Pool record view of the kind-10 quantity effect: the count lives in
   the magnitude word at +0x12. */
struct quantity_record {
    struct quantity_record far *next;
    struct quantity_record far *previous;
    unsigned int kind;          /* +0x08 */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int amount;                 /* +0x12: magnitude -- the quantity carried */
};

/* Partial view of a creature record: the pack chain at +0x18 and the
   sixteen equipment slots at +0x1c. */
struct actor_record {
    struct actor_record far *next;
    struct actor_record far *previous;
    void far *effects;          /* +0x08 */
    void far *active_state;     /* +0x0c */
    void far *quarry;           /* +0x10 */
    void far *stats;            /* +0x14 */
    struct item_node far *pack;         /* +0x18: carried-inventory chain */
    struct item_node far * far *slots;  /* +0x1c: equipment-slot pointers */
};

extern int total_actor_effect();
extern void far *find_record_by_key_8();

/* Total the load the actor carries: each item counts its grade byte
   times its kind-10 quantity (1 without one), over every equipment slot
   and the pack, seeded by the effect-0x407 total. An item filling two
   hand slots -- or the left hand and the shield arm -- counts once.
   step.c weighs this against the carry limit. */
int total_actor_inventory_value(struct actor_record far *actor)
{
    struct item_node far *item;
    struct item_node far * far *slot;
    struct quantity_record far *quantity;
    int index;
    register int item_value;
    register int total;

    total = 0;
    total = total_actor_effect(actor, 0x407, total);
    if (actor->slots != 0) {
        slot = actor->slots;
        for (index = 0; index < 16; ++index) {
            item = *slot;
            while (item != 0) {
                if (item != 0 && index == 1 &&
                    actor->slots[0] == item)
                    break;
                if (item != 0 && index == 2 &&
                    actor->slots[1] == item)
                    break;
                item_value = item->grade;
                quantity = find_record_by_key_8(item->effects_offset,
                                                  item->effects_segment,
                                                  10);
                if (quantity != 0)
                    item_value = quantity->amount * item_value;
                total += item_value;
                item = item->next;
            }
            ++slot;
        }
    }

    item = actor->pack;
    while (item != 0) {
        item_value = item->grade;
        quantity = find_record_by_key_8(item->effects_offset,
                                        item->effects_segment, 10);
        if (quantity != 0)
            item_value = quantity->amount * item_value;
        total += item_value;
        item = item->next;
    }
    return total;
}
