#include "qapi.h"
#include "gstate.h"
/* Scroll-reading command. Recovered from MAJIK.EXE. */

extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int noticing_roll(int row, int column);
#endif
#ifndef __clang__
extern int effective_seeing(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern void far *notify_matching_items();
#endif
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef __clang__
extern int total_actor_effect();
#endif
#ifndef __clang__
extern int place_current_linked_target();
#endif
#ifndef __clang__
extern int unlink_actor_node();
#endif
#ifndef __clang__
extern int run_tag_items();
#endif
#ifndef __clang__
extern int release_item_chain();
#endif
#ifndef __clang__
extern int strcpy();
#endif
#ifndef __clang__
extern int strcat();
#endif
#ifndef __clang__
extern char far *format_item_display_name();
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_NATIVE_DATA_MENU
#define read_menu_list_count (*(int near *)((unsigned char near *)&menu_display_data + 3780))
#define read_blocked_message \
    (*(char far * near *)((unsigned char near *)&menu_display_data + 20))
#define read_twitch ((char near *)&menu_display_data + 5474)
#define read_no_hands ((char near *)&menu_display_data + 5518)
#define read_blind ((char near *)&menu_display_data + 5647)
#define read_too_dark ((char near *)&menu_display_data + 5662)
#define read_flying ((char near *)&menu_display_data + 5688)
#define read_prefix ((char near *)&menu_display_data + 5714)
#define read_disintegrates ((char near *)&menu_display_data + 5727)
#define read_nothing ((char near *)&menu_display_data + 5762)
#else
static int read_menu_list_count;
static char read_blocked_text[] =
    "Hey! NO horsing around near my shop!";
static char far *read_blocked_message = read_blocked_text;
static char read_twitch[] = "your hands twitch";
static char read_no_hands[] = "You have no hands!";
static char read_blind[] = "You are blind!";
static char read_too_dark[] = "too dark to read scrolls!";
static char read_flying[] = "cannot read while flying!";
static char read_prefix[] = "You read the";
static char read_disintegrates[] = "it disintegrates after being read!";
static char read_nothing[] = "Nothing read";
#endif

/* R command: read a scroll (items passing the readable category mask). Blocked
   near the shopkeeper, when blind, in the dark, without hands, or while
   flying. A single scroll leaves play; a stack just loses one. */
int read_scroll(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_pool_record far *quantity;

    if ((actor->modes & QMAJIK_CREATURE_SHOP_RESTRICTED) != 0) {
        write_message_line(read_blocked_message);
    } else if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        write_message_line(read_blind);
    } else if (noticing_roll(actor->row, actor->column) <
               100 - effective_seeing(actor)) {
        write_message_line(read_too_dark);
    } else if (actor->equipment_slots == 0) {
        write_message_line(read_no_hands);
    } else if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(read_flying);
    } else {
        clear_screen_entries();
        item = notify_matching_items(actor, QMAJIK_CATEGORY_READABLE, 0);
        if (read_menu_list_count != 0) {
            if (item != 0) {
                strcpy(message_buffer, read_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                quantity = find_record_by_kind(
                    item->effects, QMAJIK_EFFECT_QUANTITY);
                if (quantity == 0 || quantity->magnitude == 1) {
                    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
                        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
                        /* Fumble roll: d100 against seven times the
                           effect-0x41e total over the second base stat. */
                        if (random_below(100) >
                            total_actor_effect(
                                actor, QMAJIK_TAG_DEXTERITY,
                                actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 7) {
                            write_message_line(read_twitch);
                            place_current_linked_target(actor);
                        }
                        unlink_actor_node(actor, item);
                    }
                    if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                        actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                    if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                        actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                    run_tag_items(item, QMAJIK_TAG_ON_READ);
                    release_item_chain(item);
                } else {
                    --quantity->magnitude;
                    item->row = actor->row;
                    item->column = actor->column;
                    run_tag_items(item, QMAJIK_TAG_ON_READ);
                }
                write_message_line(read_disintegrates);
                actor->stored_moves += pace_after_effects(actor);
                return 1;
            }
            write_message_line(read_nothing);
        }
    }
    return 0;
}

#undef message_buffer
