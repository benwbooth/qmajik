/* Item-poisoning action recovered from MAJIK.EXE. */

/* Record head of the item being poisoned; its effect chain hangs at
   +0x14 (catalog section 6). */
struct owner_record {
    struct owner_record far *next;      /* +0x00: pool-record chain */
    struct owner_record far *previous;  /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
    struct item_record far *effects;    /* +0x14: the item's effect chain */
};

/* Effect record whose kind is rewritten to the poisoned status. */
struct item_record {
    struct item_record far *next;     /* +0x00: pool-record chain */
    struct item_record far *previous; /* +0x04 */
    unsigned int kind;                /* +0x08: record kind */
    int handler;                      /* +0x0a: handler-table index */
    int flags;                        /* +0x0c: word the event pump dispatches on */
    int tag;                          /* +0x0e: second identifier */
    int strength;                     /* +0x10 */
    int amount;                       /* +0x12: magnitude */
};

extern int create_poison_effects();
extern int create_record_effect();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern int finish_item_poisoning();
#endif
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char poisoned_message[] =
    "item is now poisoned, spoiled, and unholy ";
#endif

/* Poison the item outright: attach the poison and record effects, turn
   the treated effect into the poisoned status kind 0x8032, run the
   poisoning finisher, and strip the leftover kind-0x3e companion. */
int poison_item(struct owner_record far *owner, struct item_record far *item)
{
    create_poison_effects(owner, item);
    create_record_effect(owner, item);
    item->kind = 0x8032;
    finish_item_poisoning(owner, item);

    item = find_record_by_key_8(owner->effects, 0x3e);
    if (item != 0)
        detach_and_free_object_run(owner, item);
    write_message_line(poisoned_message);
    return 0;
}
