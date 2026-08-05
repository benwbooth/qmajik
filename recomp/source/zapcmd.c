#include "qapi.h"
#include "gstate.h"
/* Zap-item keyboard action recovered from MAJIK.EXE. */

#define zap_hero \
    shared_game_state.hero

#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern void far *select_held_item_by_category();
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif
#ifndef __clang__
extern int run_tag_items();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define zap_nothing \
    (*(char far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_ZAP_NOTHING_POINTER_OFFSET))
#define zap_blocked \
    (*(char far * near *)((unsigned char near *)&menu_display_data + \
                         QMAJIK_ZAP_BLOCKED_POINTER_OFFSET))
#define zap_no_hands \
    ((char near *)&menu_display_data + QMAJIK_ZAP_NO_HANDS_MESSAGE_OFFSET)
#define zap_confused \
    ((char near *)&menu_display_data + QMAJIK_ZAP_CONFUSED_MESSAGE_OFFSET)
#define zap_no_charges \
    ((char near *)&menu_display_data + QMAJIK_ZAP_NO_CHARGES_MESSAGE_OFFSET)
#define zap_empty \
    ((char near *)&menu_display_data + QMAJIK_ZAP_EMPTY_MESSAGE_OFFSET)
#else
static char zap_nothing_text[] = "Nothing chosen.";
static char zap_blocked_text[] =
    "Hey! NO horsing around near my stuff!";
static char far *zap_nothing = zap_nothing_text;
static char far *zap_blocked = zap_blocked_text;
static char zap_no_hands[] = "You have no hands!";
static char zap_confused[] = "too confused to zap!";
static char zap_no_charges[] = "No charges on this puppy!";
static char zap_empty[] = "Zero charges left!";
#endif

/* The z command selects a held wand, rejects confused or shop-restricted
   actors, consumes one charge, and runs the wand's zap-action chain. */
int zap_held_wand(qmajik_actor far *actor)
{
    qmajik_pool_record far *charges_effect;
    qmajik_item far *wand;

    if (actor == zap_hero &&
        (actor->modes & QMAJIK_CREATURE_SHOP_RESTRICTED) != 0) {
        write_message_line(zap_blocked);
        goto zap_cancelled;
    }
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(zap_confused);
        goto zap_cancelled;
    }
    if (actor->equipment_slots == 0)
        goto no_equipment_slots;
    clear_screen_entries();
    wand = select_held_item_by_category(actor, QMAJIK_CATEGORY_WAND);
    if (wand == 0) {
        write_message_line(zap_nothing);
        goto zap_cancelled;
    }
    charges_effect = find_record_by_kind(
        wand->effects, QMAJIK_EFFECT_ITEM_CHARGES);
    if (charges_effect == 0) {
        write_message_line(zap_no_charges);
        goto zap_cancelled;
    }
    if (charges_effect->magnitude == 0) {
        write_message_line(zap_empty);
        actor->stored_moves +=
            pace_after_effects(actor) / QMAJIK_EMPTY_WAND_PACE_DIVISOR +
            QMAJIK_MINIMUM_PACE;
    } else {
        run_tag_items(wand, QMAJIK_TAG_ZAP_ACTION);
        --charges_effect->magnitude;
        actor->stored_moves += pace_after_effects(actor);
    }
    return 1;

no_equipment_slots:
    write_message_line(zap_no_hands);

zap_cancelled:
    return 0;
}

#undef zap_hero
