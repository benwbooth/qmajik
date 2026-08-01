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

extern void create_poison_effects(struct owner_record far *owner,
                                  struct item_record far *item);
extern void create_record_effect(struct owner_record far *owner,
                                 struct item_record far *item);
extern void finish_item_poisoning(struct owner_record far *owner,
                                  struct item_record far *item);
extern struct item_record far *find_record_by_key_8(
    struct item_record far *record, int kind);
extern void remove_chain_record(struct owner_record far *owner,
                                struct item_record far *record);
extern void display_action_message(char far *message);

static char poisoned_message[] =
    "item is now poisoned, spoiled, and unholy ";

int poison_item(struct owner_record far *owner, struct item_record far *item)
{
    create_poison_effects(owner, item);
    create_record_effect(owner, item);
    item->kind = 0x8032;
    finish_item_poisoning(owner, item);

    item = find_record_by_key_8(owner->items, 0x3e);
    if (item != 0)
        remove_chain_record(owner, item);
    display_action_message(poisoned_message);
    return 0;
}
