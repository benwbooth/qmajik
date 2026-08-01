/* Inventory item selection and dropping recovered from MAJIK.EXE. */

struct drop_inventory {
    void far *primary;
    void far *secondary;
    void far *tertiary;
};

struct drop_actor {
    char unused_00[0x1c];
    struct drop_inventory far *inventory;
};

struct drop_source {
    char unused_00[0x12];
    int amount;
};

extern int drop_choice_count;
static char drop_nothing_message[] = "nothing in hand!";
static char drop_choice_prompt[] = "which hand? ";
static char drop_missing_message[] = "must have item in hand!";
static char drop_finished_message[] = "it explodes into fine shards";
extern void begin_drop_choice(void);
extern void add_drop_choice(void far *item, void far *unused);
extern void far *select_drop_choice(char far *prompt, int allow_cancel);
extern int drop_choice_is_allowed(void far *item,
                                  struct drop_source far *source);
extern int drop_random_below(int bound);
extern void release_dropped_item(void far *item);
extern void show_drop_message_code(int code);
extern void show_drop_message(char far *message);

int drop_inventory_item(struct drop_actor far *actor,
                        struct drop_source far *source)
{
    void far *item;

    begin_drop_choice();
    item = actor->inventory->primary;
    if (item != 0)
        add_drop_choice(item, 0);

    item = actor->inventory->secondary;
    if (item != 0 && item != actor->inventory->primary &&
        item != actor->inventory->tertiary)
        add_drop_choice(item, 0);

    if (drop_choice_count == 0) {
        show_drop_message(drop_nothing_message);
    } else {
        if (drop_choice_count > 1) {
            item = select_drop_choice(drop_choice_prompt, 1);
        } else {
            if ((item = actor->inventory->primary) == 0)
                item = actor->inventory->secondary;
        }

        if (item == 0) {
            show_drop_message(drop_missing_message);
        } else if (drop_choice_is_allowed(item, source) &&
                   drop_random_below(100) < source->amount * 2) {
            if (actor->inventory->secondary == item)
                actor->inventory->secondary = 0;
            if (actor->inventory->primary == item)
                actor->inventory->primary = 0;
            release_dropped_item(item);
            show_drop_message_code(14);
            show_drop_message(drop_finished_message);
        }
    }
    return 0;
}
