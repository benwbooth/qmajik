/* Item-poisoning action recovered from MAJIK.EXE. */

struct owner_record {
    char unused_00[0x14];
    struct item_record far *items;
};

struct item_record {
    char unused_00[8];
    unsigned int kind;
    char unused_0a[8];
    int amount;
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

int poison_item(struct owner_record far *owner, struct item_record far *item)
{
    create_poison_effects(owner, item);
    create_record_effect(owner, item);
    item->kind = 0x8032;
    finish_item_poisoning(owner, item);

    item = find_record_by_key_8(owner->items, 0x3e);
    if (item != 0)
        detach_and_free_object_run(owner, item);
    write_message_line(poisoned_message);
    return 0;
}
