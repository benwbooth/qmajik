#include "gstate.h"
/* Curse-removal resource update recovered from MAJIK.EXE. */

/* The cursed item: the curse records hang on its +0x14 effect chain. */
struct item_owner {
    struct item_owner far *next;
    struct item_owner far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;
    void far *effects;          /* +0x14 the chain hanging beneath the record */
};

/* Effect-record view; only the magnitude word at +0x12 is read. */
struct item_record {
    struct item_record far *next;
    struct item_record far *previous;
    int kind;
    int handler;
    int flags;
    int tag;
    int strength;
    int magnitude;              /* +0x12 curse weight / uncurse power */
};

/* Game-state view (catalog 11). */
struct focus_state_record {
    char game_state_head[0x135];
    void far *acting_creature;  /* +0x135 record whose action is being run */
    int message_line;           /* +0x139 which message line is next */
    void far *screen_cells;     /* +0x13b glyph/attribute grid (0x4_06AB) */
    void far *creature_list;    /* +0x13f live-creature chain head (0x4_06AF) */
    void far *hero;             /* +0x143 the hero pointer (0x4_06B3) */
};

#define focus_state \
    (*(struct focus_state_record *)QMAJIK_GAME_DATA_BASE)
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();
extern int write_message_line(char far *message);

static char uncursed_message[] = "item is uncursed";
static char still_cursed_message[] = "item is still cursed";

/* Spend an uncurse of the source's magnitude against the kind-0x80
   curse records (catalog 8: the inversion mark) on the item's effect
   chain, detaching every curse the remaining power covers; the result
   is reported only when the acting creature is the hero. */
int remove_item_curse(struct item_owner far *cursed_item,
                      struct item_record far *source)
{
    struct item_record far *curse;
    int remaining = source->magnitude;

    curse = (struct item_record far *)find_record_by_key_8(cursed_item->effects, 0x80);
    while (curse != 0 && remaining > 0) {
        remaining = remaining - curse->magnitude;
        if (remaining >= 0) {
            detach_and_free_object_run(cursed_item, curse);
            curse = (struct item_record far *)find_record_by_key_8(cursed_item->effects, 0x80);
        }
    }
    if (focus_state.acting_creature == focus_state.hero) {
        if (curse == 0)
            write_message_line(uncursed_message);
        else
            write_message_line(still_cursed_message);
    }
    return 0;
}
