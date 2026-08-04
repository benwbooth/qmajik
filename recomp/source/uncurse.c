#include "gstate.h"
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

#define focus_state \
    (*(struct focus_state_record *)QMAJIK_GAME_DATA_BASE)
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();
extern int write_message_line(char far *message);

static char uncursed_message[] = "item is uncursed";
static char still_cursed_message[] = "item is still cursed";

int remove_item_curse(struct item_owner far *owner,
                      struct item_record far *item)
{
    struct item_record far *record;
    int remaining = item->amount;

    record = (struct item_record far *)find_record_by_key_8(owner->items, 0x80);
    while (record != 0 && remaining > 0) {
        remaining = remaining - record->amount;
        if (remaining >= 0) {
            detach_and_free_object_run(owner, record);
            record = (struct item_record far *)find_record_by_key_8(owner->items, 0x80);
        }
    }
    if (focus_state.focus == focus_state.current_actor) {
        if (record == 0)
            write_message_line(uncursed_message);
        else
            write_message_line(still_cursed_message);
    }
    return 0;
}
