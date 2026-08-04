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
extern unsigned char far nd005;
#define drop_choice_count (*(int far *)(&nd005 + 3780))
static char drop_nothing_message[] = "nothing in hand!";
static char drop_choice_prompt[] = "which hand? ";
static char drop_missing_message[] = "must have item in hand!";
static char drop_finished_message[] = "it explodes into fine shards";
int drop_inventory_item(struct drop_actor far *actor,
                        struct drop_source far *source)
{
    void far *item;

    clear_screen_entries();
    item = actor->inventory->primary;
    if (item != 0)
        add_text_list_entry(item, 0);

    item = actor->inventory->secondary;
    if (item != 0 && item != actor->inventory->primary &&
        item != actor->inventory->tertiary)
        add_text_list_entry(item, 0);

    if (drop_choice_count == 0) {
        write_message_line(drop_nothing_message);
    } else {
        if (drop_choice_count > 1) {
            item = select_menu_list_record(drop_choice_prompt, 1);
        } else {
            if ((item = actor->inventory->primary) == 0)
                item = actor->inventory->secondary;
        }

        if (item == 0) {
            write_message_line(drop_missing_message);
        } else if (apply_potion_effect(item, source) &&
                   random_below(100) < source->amount * 2) {
            if (actor->inventory->secondary == item)
                actor->inventory->secondary = 0;
            if (actor->inventory->primary == item)
                actor->inventory->primary = 0;
            release_pooled_chain(item);
            play_sound_effect(14);
            write_message_line(drop_finished_message);
        }
    }
    return 0;
}

#undef drop_choice_count
