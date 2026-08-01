/* Curse-removal resource update recovered from MAJIK.EXE. */

struct item_owner {
    char unused_00[0x14];
    void far *items;
};

struct item_record {
    char unused_00[0x12];
    int amount;
};

struct focus_state_record {
    char unused_0000[0x135];
    void far *focus;
    char unused_0139[0x0a];
    void far *current_actor;
};

extern struct focus_state_record focus_state;
extern struct item_record far *find_record(void far *records, int kind);
extern void remove_owned_record(struct item_owner far *owner,
                                struct item_record far *record);
extern void display_message(char far *message);

static char uncursed_message[] = "item is uncursed";
static char still_cursed_message[] = "item is still cursed";

int remove_item_curse(struct item_owner far *owner,
                      struct item_record far *item)
{
    struct item_record far *record;
    int remaining = item->amount;

    record = find_record(owner->items, 0x80);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->amount;
        if (remaining >= 0) {
            remove_owned_record(owner, record);
            record = find_record(owner->items, 0x80);
        }
    }
    if (focus_state.focus == focus_state.current_actor) {
        if (record == 0)
            display_message(uncursed_message);
        else
            display_message(still_cursed_message);
    }
    return 0;
}
