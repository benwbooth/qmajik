#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Potion and fountain quaff command. Recovered from MAJIK.EXE. */
/* Q quaff action recovered from MAJIK.EXE. */

/* Effect record (recomp/NAMING.md): searched by its kind word; the
   kind-10 quantity record keeps its count in the magnitude word. */
/* 11-byte kind entry within a class table (catalog 7). */
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
/* The floor lists at 0x4_0ACA. */
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
/* Per-class kind-table pointers (the class-table region at 0x4_4C67). */
#define quaff_class_tables \
    ((qmajik_item_kind far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The fountain's kind entry: the item on the square is a fountain when
   its class and kind resolve here. */
#define fountain_kind_entry \
    (*(qmajik_item_kind far *)(&item_definition_data + 16193U))
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define menu_list_count QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
#ifndef __clang__
extern void far *find_record_by_kind();
#endif
#ifndef __clang__
extern unsigned int read_key_code(void);
#endif
#ifndef __clang__
extern int activate_special_object(qmajik_actor far *actor);
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern qmajik_item far *notify_matching_items(
    qmajik_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
#endif
#ifndef __clang__
extern int random_below(int upper);
#endif
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef __clang__
extern int total_actor_effect(qmajik_actor far *actor,
                              int tag, int base);
#endif
#endif
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef __clang__
extern int place_current_linked_target(qmajik_actor far *actor);
#endif
#endif
#ifndef __clang__
extern int unlink_actor_node(qmajik_actor far *actor,
                             qmajik_item far *item);
#endif
#ifndef __clang__
extern int run_tag_items(qmajik_item far *item,
                                       int wanted_tag);
#endif
#ifndef __clang__
extern int release_item_chain(qmajik_item far *item);
#endif
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef __clang__
extern void copy_text(char far *buffer, char far *text);
#endif
#ifndef __clang__
extern void append_text(char far *buffer, char far *text);
#endif
#endif
#endif
#ifndef __clang__
extern char far *format_item_display_name(qmajik_item far *item);
#endif
#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern int pace_after_effects();
#endif

#ifdef QMAJIK_ITEM_COMMAND_DATA_OWNER
#define quaff_confused ((char near *)&item_command_data + 910)
#define quaff_fountain_prompt ((char near *)&item_command_data + 933)
#define quaff_prefix ((char near *)&item_command_data + 960)
#define quaff_twitch ((char near *)&item_command_data + 974)
#define quaff_nothing ((char near *)&item_command_data + 992)
#define quaff_no_hands ((char near *)&item_command_data + 1008)
#else
static char quaff_confused[] = "too confused to quaff!";
static char quaff_fountain_prompt[] = "drink from fountain? (y/n)";
static char quaff_prefix[] = "You drink the";
static char quaff_twitch[] = "your hands twitch";
static char quaff_nothing[] = "Nothing quaffed";
static char quaff_no_hands[] = "You have no hands!";
#endif

/* The q command: quaff. A shop-restricted hero is scolded; a
   confused one cannot pour. A fountain on the
   square offers a drink first ('y' runs the fountain's special
   action). Otherwise the quaffable carried items (mask 0x2000) are
   listed and the chosen potion's tag-0x41c records -- the drink's
   effects -- are run. A potion drunk from the pack risks a fumble
   (effect 0x41e over the second base stat, times six, against a d100:
   a twitch drops what the hero holds) and is unlinked from the pack;
   the record is freed when its kind-10 quantity runs out, else one
   dose is decremented. Success costs a turn of action credit. */
int quaff_item(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_pool_record far *record;

    if (shared_game_state.hero == actor &&
        (actor->modes & QMAJIK_CREATURE_SHOP_RESTRICTED) != 0) {
        write_message_line(action_blocked_message);
    } else if (find_record_by_kind(
                   actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(quaff_confused);
    } else {
        item = special_object_lists[
            shared_game_state.grid[actor->row][actor->column].floor_list];
        while (item != 0) {
            if (quaff_class_tables[item->item_class] + item->kind ==
                &fountain_kind_entry) {
                write_message_line(quaff_fountain_prompt);
                if (read_key_code() == 'y') {
                    activate_special_object(actor);
                    goto quaff_succeeded;
                }
            }
            item = item->next;
        }

        if (actor->equipment_slots != 0) {
            clear_screen_entries();
            item = notify_matching_items(actor, QMAJIK_CATEGORY_QUAFFABLE, 0);
            if (menu_list_count != 0) {
                if (item != 0) {
                    copy_text(message_buffer, quaff_prefix);
                    append_text(message_buffer,
                                format_item_display_name(item));
                    write_message_line(message_buffer);
                    record = find_record_by_kind(
                        item->effects, QMAJIK_EFFECT_QUANTITY);
                    item->row = actor->row;
                    item->column = actor->column;
                    if (record == 0 || record->magnitude == 1) {
                        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
                            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
                            if (random_below(100) >
                                total_actor_effect(
                                    actor, QMAJIK_TAG_DEXTERITY,
                                    actor->stats->base_stats[QMAJIK_FUMBLE_BASE_STAT_INDEX]) * 6) {
                                write_message_line(quaff_twitch);
                                place_current_linked_target(actor);
                            }
                            unlink_actor_node(actor, item);
                        }
                        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                        run_tag_items(item, QMAJIK_TAG_ITEM_SHATTER);
                        release_item_chain(item);
                    } else {
                        --record->magnitude;
                        run_tag_items(item, QMAJIK_TAG_ITEM_SHATTER);
                    }
quaff_succeeded:
                    actor->stored_moves += pace_after_effects(actor);
                    return 1;
                }
                write_message_line(quaff_nothing);
            }
        } else {
            write_message_line(quaff_no_hands);
        }
    }
    return 0;
}

#undef action_blocked_message
#undef menu_list_count
#undef message_buffer
#undef fountain_kind_entry
#undef quaff_class_tables
#undef special_object_lists
#undef special_shared
