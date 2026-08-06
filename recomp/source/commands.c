#define QMAJIK_TURBO_CALL_HEADER "cmdcall.h"
#include "qconst.h"
/* Player command dispatch and action implementations (segment C1721). */

/* ===== Begin inlined source: CMDDATA.C ===== */
/* Command messages recovered from MAJIK.EXE in original data order. */
#include "cmddata.h"

unsigned char command_message_data[2] = {0, 0};

char cmd_cast_unavailable[] = "can't cast spells!";
char cmd_cast_too_dark[] = "too dark to read the spellbook!";
char cmd_cast_words_swim[] = "the words swim around on the page";
char cmd_cast_blind[] = "can't cast a spell while blind!";
char cmd_cast_flying[] = "can't cast a spell while flying";
char cmd_cast_confused[] = "too confused to cast!";
char cmd_cast_no_book[] = "no spellbook in pack";
char cmd_cast_which_book[sizeof("which book") - 1] = "which book";
char cmd_operate_question[] = "?";
char cmd_cast_none[] = "none";
char cmd_cast_cannot_read[] = "can't read this spellbook!";
char cmd_cast_no_pages[] = "no pages in spellbook!";
char cmd_cast_which_page[] = "which page?";
char cmd_cast_headache[] = "the effort causes a headache";
char cmd_cast_which_spell[] = "which spell?";
char cmd_cast_level_prompt[] = "Cast at what level? [%d - %d]";
char cmd_cast_level_too_high[] = "level must be 30 or less";
char cmd_cast_aborted[] = "aborted";
char cmd_cast_not_enough_mana[] = "not enough mana!";
char cmd_cast_silence[] = "no spell can be cast in the profound silence!";
char cmd_cast_begin[] = "begin casting";
char cmd_pending_missing_command[] = "cII1";
char cmd_pending_missing_subject[] = "cII2";
char cmd_direction_prompt_message[] = "which direction?";
char cmd_direction_invalid_message[] = "arrows to indicate direction or <esc>";
char cmd_operate_flying[] = "can't operate things while flying!";
char cmd_operate_monster[] = "the monster is in the way!";
char cmd_operate_bounds[] = "out of bounds";
char cmd_operate_nothing_chosen[] = "nothing chosen";
char cmd_operate_close[sizeof("close ") - 1] = "close ";
char cmd_pickup_article[] = "the";
char cmd_operate_bad_key[] = "please enter y or n";
char cmd_operate_open[] = "open the";
char cmd_operate_nothing[] = "nothing to operate";
char cmd_search_found_message[] = "you discover something hidden";
char cmd_open_lock_missing_closed[] = "od1";
char cmd_open_lock_concealed[] = "operate what?";
char cmd_open_lock_locked[] = "it is locked";
char cmd_open_lock_key_used[] = "you use the key in your hand";
char cmd_open_lock_success[] = "you unlock it!";
char cmd_open_lock_failure[] = "it will not unlock!";
char cmd_open_lock_pick_used[] = "you use the picklock in your hand";
char cmd_open_lock_wrong_profession[] = "not being a Thief, you have no luck";
char cmd_open_lock_player_prefix[] = "you open the";
char cmd_missing_close_record_877[] = "cd1";
char cmd_close_message_prefix[] = "you close the";
char cmd_eat_prefix[] = "you eat the";
char cmd_eat_no_hands[] = "you have no hands!";
char cmd_bash_flying[] = "can't bash while flying!";
char cmd_bash_levitated[] = "can't bash while levitated!";
char cmd_bash_target_with_shield[] = "you bash it with your shield!";
char cmd_bash_target[] = "you bash it!";
char cmd_bash_nothing[] = "nothing to bash";
char cmd_bash_what[] = "Bash what?";
char cmd_bash_with_shield[] = "you bash with your shield!";
char cmd_bash_ouch[] = "owwwwwwwch!";
char cmd_bash_self_death[] = "you bashed yourself to death";
char cmd_bash_explodes[] = "it explodes in your face!";
char cmd_bash_break_lock[] = "you break the lock!";
char cmd_kick_flying[] = "you are flying and can't kick";
char cmd_kick_monster[] = "you kick the monster";
char cmd_kick_off_balance[] = "you are off balance";
char cmd_kick_nothing[] = "nothing to kick";
char cmd_kick_what[] = "Kick what?";
char cmd_kick_object[] = "you kick it!";
char cmd_kick_ouch[] = "Yoweeee!";
char cmd_kick_self_death[] = "you kicked yourself to death";
char cmd_examine_darkness[] = "you peer into the darkness, to no avail!";
char cmd_examine_cannot_see[] = "you can't see that spot very well";
char cmd_examine_blind[] = "you are blind!";
char cmd_examine_colors[] = "you gaze at the pretty colors for a while!";
char cmd_examine_actor_prefix[] = "you see a ";
char cmd_examine_tame[] = "tame ";
char cmd_examine_looks[] = "it looks ";
char cmd_examine_stunned[] = "stunned! ";
char cmd_examine_blinded[] = "blinded! ";
char cmd_examine_paralyzed[] = "paralyzed! ";
char cmd_examine_confused[] = "confused! ";
char cmd_examine_levitated[] = "levitated! ";
char cmd_examine_alert[] = "alert!";
char cmd_examine_flying[] = " it is flying!";
char cmd_examine_after_you[] = "it is after you!";
char cmd_examine_attacking[] = "it is attacking a ";
char cmd_examine_wandering[] = "it is wandering";
char cmd_examine_target_visible[] = "it can see its target!";
char cmd_examine_target_hidden[] = "it can't see its target!";
char cmd_examine_casting[] = "it is casting";
char cmd_examine_sleepy[] = "it is sleepy";
char cmd_examine_holding[] = "it has a";
char cmd_examine_right_hand[] = " in its right hand";
char cmd_examine_left_hand[] = " in its left hand";
char cmd_examine_hungry[] = "it is hungry";
char cmd_examine_items_key[] = "hit any key to see the items";
char cmd_examine_items_prompt[] = "you see the following:";
char cmd_examine_one_item[] = "you see a%s";
char cmd_examine_cloud[] = "you see a cloud";
char cmd_examine_pool[] = "you see a pool";
char cmd_examine_floor[] = "you see the floor";
char cmd_examine_wall[] = "you see a forbidding stone wall";
char cmd_disarm_flying[] = "can't disarm traps while flying!";
char cmd_disarm_confused[] = "too confused to disarm!";
char cmd_disarm_nothing_available[] = "nothing to disarm";
char cmd_disarm_prompt[] = "disarm what trap?";
char cmd_disarm_nothing_chosen[] = "disarm nothing";
char cmd_disarm_attempt[] = "you attempt to disarm it!";
char cmd_disarm_success[] = "you disarm it!";
char cmd_jump_flying_message[] = "you are flying and can't jump";
char cmd_jump_levitated_message[] = "can't jump while levitated!";
char cmd_jump_whoosh_message[] = "Whoosh!!!";
char cmd_jump_tired_message[] = "you are tired, better wait";
char cmd_jump_heavy_message[] = "too heavy to jump!";
char cmd_jump_short_message[] = "you don't jump very far";
char cmd_jump_far_message[] = "you leap some distance!";
char cmd_pickup_no_hands[] = "can't pick up without hands!";
char cmd_pickup_flying[] = "can't touch the ground while flying!";
char cmd_pickup_levitated[] = "can't touch the ground while levitated";
char cmd_pickup_grope[] = "you grope around on the floor";
char cmd_pickup_nothing_here[] = "nothing to pick up here!";
char cmd_pickup_prompt[] = "Pick up what?";
char cmd_pickup_nothing[] = "nothing picked";
char cmd_pickup_too_big[] = "It's too big!";
char cmd_pickup_out_of_container[] = "taking item out of container";
char cmd_pickup_two_hands[] = " requires two hands";
char cmd_pickup_pack_prefix[] = "you put the";
char cmd_pickup_pack_suffix[] = " in your pack";
char cmd_pickup_prefix[] = "you pick up a";
char cmd_missing_throw_item_message[] = "mt1";
char cmd_throwing_message_format[] = "the %s throws a";
char cmd_other_actor_impact_format[] = "the%s hits the ";
char cmd_player_impact_format[] = "the%s hits you";
char cmd_shattered_impact_message[] = "it shatters!!!";
char cmd_interrupted_impact_message[] = "the spell is interrupted";
char cmd_waking_impact_format[] = "the %s";
char cmd_waking_impact_suffix[] = " wakes up";
char cmd_shield_player_prefix[] = "your shield ";
char cmd_shield_actor_prefix_format[] = "the %s's shield ";
char cmd_shield_blocks[] = "blocks ";
char cmd_shield_deflects[] = "deflects ";
char cmd_shield_blow_suffix[] = "the blow!";
char cmd_shield_broken_message[] = "your shield is broken!";
char cmd_name_target_prompt[] = "name (m)onster, (i)tem, <esc> ";
char cmd_name_storage_full[] = "you can't remember that many names";
char cmd_name_no_monster[] = "no monster there!";
char cmd_name_existing_action_prompt[] = "(c)hange name or (d)elete name, <esc> ";
char cmd_name_monster_prompt[] = "what name? ";
char cmd_name_changing_monster[] = "changing monster's name";
char cmd_name_item_location_prompt[] = "name item on (f)loor or in your (e)quipment?";
char cmd_name_no_item[] = "no item here!";
char cmd_name_item_prompt[] = "name what? ";
char cmd_name_no_equipment[] = "not wearing anything";
char cmd_name_changing_item[] = "changing item's name";
/* ===== End inlined source: CMDDATA.C ===== */

/* ===== Begin inlined source: castsel.c ===== */
#include "qconst.h"
/* Original spellbook selection and cast-action translation unit. */

/* ===== Begin inlined source: bookfind.c ===== */
#include "qapi.h"
#include "actors.h"
/* Spellbook selection from the pack chain, recovered from MAJIK.EXE. */

typedef qmajik_item linked_item;

extern unsigned char item_definition_data;
#define definition_groups \
    ((char far * far *)(&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The spellbook kind's variant table (item_definition_data+10374); a kind entry whose
   variants pointer (+0x05, catalog 7) is this address is a spellbook. */
#define special_definition \
    (*(char far *)(&item_definition_data + 10374U))

/* List every plain (variant 0) spellbook in the holder's pack: an item
   qualifies when its 11-byte kind entry carries the spellbook variant
   table. Grouped followers (flags bit 0) are skipped past. Returns the
   last spellbook listed, or null when the pack holds none. */
linked_item far *list_pack_spellbooks(qmajik_actor far *holder)
{
    linked_item far *item = holder->inventory;
    linked_item far *listed_spellbook = 0;

    while (item != 0) {
        if (*(void far * far *)(definition_groups[item->item_class] +
                               (unsigned int)item->kind * 11 + 5) ==
                (void far *)&special_definition &&
            item->variant == 0) {
            add_text_list_entry(item, 0);
            listed_spellbook = item;
            while (item != 0) {
                if ((item->flags & 1) == 0)
                    break;
                item = item->next;
            }
        }
        item = item->next;
    }
    return listed_spellbook;
}

#undef special_definition
#undef definition_groups
/* ===== End inlined source: bookfind.c ===== */
/* ===== Begin inlined source: nodepick.c ===== */
#include "qapi.h"
#include "items.h"
/* Spellbook-page selection recovered from MAJIK.EXE. */


/* List the pages bound behind a spellbook: walk the items grouped after
   it (flags bit 0 continues the group) and list each whose effect chain
   answers to key 0x464. Returns the last page listed, or null. */
qmajik_item far *list_spellbook_pages(qmajik_item far *node)
{
    qmajik_item far *listed_page;

    listed_page = 0;
    if (node != 0) {
        for (node = node->next; node != 0; node = node->next) {
            if (find_record_by_tag(
                    node->effects, QMAJIK_TAG_SPELL_LIBRARY) != 0) {
                add_text_list_entry(node, 0);
                listed_page = node;
            }
            if ((node->flags & QMAJIK_ITEM_CHAINED) == 0)
                break;
        }
    }
    return listed_page;
}
/* ===== End inlined source: nodepick.c ===== */
/* ===== Begin inlined source: castcmd.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "bestaddr.h"
#include "gstate.h"
#include "effects.h"
#include "events.h"
#include "menus.h"
/* Spell-casting command. Recovered from MAJIK.EXE. */

enum spell_cast_layout {
    SPELL_CAST_CLASS_GROUPS_DATA_OFFSET = 12612
};

#define SPELL_CAST_FIELD_LIST_POINTER_OFFSET 8U
#define SPELL_CAST_MINIMUM_ACTION_BACK_OFFSET 462U

enum spell_cast_message_offset {
    SPELL_CAST_DEFAULT_OPTION_OFFSET = 0,
    SPELL_CAST_UNAVAILABLE_TEXT_OFFSET = 2,
    SPELL_CAST_DARK_TEXT_OFFSET = 21,
    SPELL_CAST_SWIMMING_WORDS_TEXT_OFFSET = 53,
    SPELL_CAST_BLIND_TEXT_OFFSET = 87,
    SPELL_CAST_FLYING_TEXT_OFFSET = 119,
    SPELL_CAST_CONFUSED_TEXT_OFFSET = 151,
    SPELL_CAST_NO_BOOK_TEXT_OFFSET = 173,
    SPELL_CAST_BOOK_PROMPT_OFFSET = 194,
    SPELL_CAST_NONE_TEXT_OFFSET = 206,
    SPELL_CAST_UNREADABLE_BOOK_TEXT_OFFSET = 211,
    SPELL_CAST_NO_PAGES_TEXT_OFFSET = 238,
    SPELL_CAST_PAGE_PROMPT_OFFSET = 261,
    SPELL_CAST_HEADACHE_TEXT_OFFSET = 273,
    SPELL_CAST_SPELL_PROMPT_OFFSET = 302,
    SPELL_CAST_LEVEL_PROMPT_OFFSET = 315,
    SPELL_CAST_LEVEL_LIMIT_TEXT_OFFSET = 345,
    SPELL_CAST_ABORTED_TEXT_OFFSET = 370,
    SPELL_CAST_MANA_TEXT_OFFSET = 378,
    SPELL_CAST_SILENCE_TEXT_OFFSET = 395,
    SPELL_CAST_BEGIN_TEXT_OFFSET = 441
};

enum spell_cast_rule {
    SPELL_CAST_LIGHT_ROLL_FACES = 100,
    SPELL_CAST_HERO_LEVELS_PER_SPELL_LEVEL = 3,
    SPELL_CAST_LEVEL_BASE = 1,
    SPELL_CAST_MAXIMUM_LEVEL = 30,
    SPELL_CAST_HEADACHE_VARIANT_INDEX = 115,
    SPELL_CAST_COMPLETION_EVENT = 133
};

#define SPELL_CAST_ANY_TRADITION_MASK 0x0018U
#define SPELL_CAST_FIRST_TRADITION_MASK 0x0008U
#define SPELL_CAST_SECOND_TRADITION_MASK 0x0010U
#define SPELL_CAST_FIRST_BOOK_FLAG 0x0040U

#define name_group_table_base \
    ((unsigned char far *)&bestiary_data + \
     SPELL_CAST_CLASS_GROUPS_DATA_OFFSET)
extern unsigned char master_variant_table_end;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define cast_class_groups \
    ((qmajik_actor_kind far *)name_group_table_base)
#define cast_spell_definitions \
    ((qmajik_action_definition far *) \
         (&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define cast_map \
    (*(qmajik_index_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define cast_hero \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
#define special_field_lists \
    (*(qmajik_pool_record far * far * far *) \
         (&floor_list_table + SPELL_CAST_FIELD_LIST_POINTER_OFFSET))
#define SPELL_ACTION_COST(definition) ((definition)->definition_parameters[0])
#define SPELL_MANA_COST(definition) ((definition)->definition_parameters[1])
#define SPELL_REQUIRED_LEVEL(definition) ((definition)->definition_parameters[2])
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define action_blocked_message \
    QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define message_buffer shared_message_buffer
#define minimum_action_value \
    (*(unsigned char far *)(&master_variant_table_end - \
                            SPELL_CAST_MINIMUM_ACTION_BACK_OFFSET))

#define list_pack_spellbooks(actor)                                      \
    ((qmajik_item far *)list_pack_spellbooks(                            \
        (struct item_holder far *)(actor)))
#define list_spellbook_pages(item)                                       \
    ((qmajik_item far *)list_spellbook_pages(                            \
        (struct flagged_node far *)(item)))

#define default_spellcast_option \
    QMAJIK_COMMAND_WORD(SPELL_CAST_DEFAULT_OPTION_OFFSET)

/* The 'c' command: cast from a spellbook. The class template's traits
   word must allow casting; light, sight, calm (no kind-0x89 confusion)
   and freedom from mode bits 4/0x10/0x80 are all required. The caster
   picks a book from the pack (its flags 0x40/0x80 must suit the class
   tradition), then a page, then a spell record (kind 0x8000|n indexes
   the 33-byte spell table). A page above the caster's spell level (one
   per three hero levels) only causes a headache (master-variant 0x73).
   Casting pays the spell's move and mana costs -- a kind-0x98 muffling
   field on the square silences it -- and queues a kind-0x85 completion
   event holding the spell and the chosen level. */
int cast_spell(qmajik_actor far *actor)
{
    qmajik_item far *selected_book_or_page;
    qmajik_pool_record far *spell_record;
    int minimum_level;
    qmajik_event_record far *pending_event;
    qmajik_actor_template far *class_definition;
    register int cast_level;
    register int actor_level;

    class_definition =
        cast_class_groups[actor->kind_index].variants;
    class_definition += actor->variant;
    if ((class_definition->traits & SPELL_CAST_ANY_TRADITION_MASK) == 0) {
        write_message_line(cmd_cast_unavailable);
        goto failed;
    }
    if (noticing_roll(actor->row, actor->column) <
        SPELL_CAST_LIGHT_ROLL_FACES - effective_seeing(actor)) {
        write_message_line(cmd_cast_too_dark);
        goto failed;
    }
    if ((actor->state_flags & QMAJIK_CREATURE_CONFUSED) != 0) {
        write_message_line(cmd_cast_words_swim);
        goto failed;
    }
    if (actor == cast_hero &&
        (actor->modes & QMAJIK_CREATURE_CASTING) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        write_message_line(cmd_cast_blind);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_cast_flying);
        goto failed;
    }
    if (find_record_by_kind(actor->effects, QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(cmd_cast_confused);
        goto failed;
    }

    clear_screen_entries();
    selected_book_or_page = list_pack_spellbooks(actor);
    if (menu_list_count == 0) {
        write_message_line(cmd_cast_no_book);
        goto failed;
    }
    if (menu_list_count > 1)
        selected_book_or_page =
            select_menu_list_record(cmd_cast_which_book, 0);
    if (selected_book_or_page == 0)
        goto none_selected;

    if ((class_definition->traits & SPELL_CAST_ANY_TRADITION_MASK) !=
            SPELL_CAST_ANY_TRADITION_MASK &&
        (((class_definition->traits & SPELL_CAST_FIRST_TRADITION_MASK) != 0 &&
          (selected_book_or_page->flags & SPELL_CAST_FIRST_BOOK_FLAG) == 0) ||
         ((class_definition->traits & SPELL_CAST_SECOND_TRADITION_MASK) != 0 &&
          (selected_book_or_page->flags &
           QMAJIK_ITEM_BOOK_TRADITION_TWO) == 0))) {
        write_message_line(cmd_cast_cannot_read);
        goto failed;
    }

    clear_screen_entries();
    selected_book_or_page = list_spellbook_pages(selected_book_or_page);
    if (menu_list_count == 0) {
        write_message_line(cmd_cast_no_pages);
        goto failed;
    }
    if (menu_list_count > 1)
        selected_book_or_page =
            select_menu_list_record(cmd_cast_which_page, 0);
    if (selected_book_or_page == 0)
        goto none_selected;

    if ((spell_record = selected_book_or_page->effects) != 0) {
        while (spell_record != 0) {
            if ((spell_record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0) {
                if (SPELL_REQUIRED_LEVEL(&cast_spell_definitions[
                        spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]) >
                    actor->level / SPELL_CAST_HERO_LEVELS_PER_SPELL_LEVEL +
                        SPELL_CAST_LEVEL_BASE) {
                    write_message_line(cmd_cast_headache);
                    create_actor_attachment(
                        actor, QMAJIK_MASTER_VARIANT_MARK |
                                   SPELL_CAST_HEADACHE_VARIANT_INDEX);
                    actor->stored_moves += minimum_action_value;
                    goto succeeded;
                }
                break;
            }
            spell_record = spell_record->next;
        }
    }

build_spell_menu:
    clear_screen_entries();
    spell_record = selected_book_or_page->effects;
    goto continue_spell_scan;

add_spell_entry:
    if ((spell_record->kind & QMAJIK_MASTER_VARIANT_MARK) != 0)
        add_text_list_entry(spell_record, 0);
    while ((spell_record->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
        spell_record = spell_record->next;
    if (spell_record != 0)
        spell_record = spell_record->next;

continue_spell_scan:
    if (spell_record != 0)
        goto add_spell_entry;

    spell_record = select_ability_from_menu(cmd_cast_which_spell, 1);
    if (spell_record != 0)
        goto spell_selected;

none_selected:
    write_message_line(cmd_cast_none);
    goto failed;

spell_selected:
    if (default_spellcast_option == 0)
        goto default_level;

    minimum_level =
        (SPELL_REQUIRED_LEVEL(&cast_spell_definitions[
             spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]) -
         SPELL_CAST_LEVEL_BASE) *
            SPELL_CAST_HERO_LEVELS_PER_SPELL_LEVEL +
        SPELL_CAST_LEVEL_BASE;
    actor_level = actor->level;
    sprintf(message_buffer, cmd_cast_level_prompt,
                   minimum_level, actor_level);
    write_message_line(message_buffer);
    read_text_input(message_buffer);
    if (message_buffer[0] == '\0')
        cast_level = actor_level;
    else
        cast_level = atol(message_buffer);
    if (cast_level < SPELL_CAST_LEVEL_BASE ||
        cast_level > SPELL_CAST_MAXIMUM_LEVEL) {
        if (cast_level > SPELL_CAST_MAXIMUM_LEVEL)
            write_message_line(cmd_cast_level_too_high);
        else
            write_message_line(cmd_cast_aborted);
        goto failed;
    }
    goto level_ready;

failed:
    return 0;

default_level:
    cast_level = actor->level;

level_ready:

    actor->stored_moves +=
        SPELL_ACTION_COST(&cast_spell_definitions[
            spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]);
    if (actor->stats->mana <
        SPELL_MANA_COST(&cast_spell_definitions[
            spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK])) {
        write_message_line(cmd_cast_not_enough_mana);
        goto succeeded;
    }
    actor->stats->mana -=
        SPELL_MANA_COST(&cast_spell_definitions[
            spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]);

    if (find_record_by_kind(
            special_field_lists[
                cast_map[actor->row][actor->column].record_list],
            QMAJIK_EFFECT_SILENCING_FIELD) != 0) {
        write_message_line(cmd_cast_silence);
        goto succeeded;
    }

    set_record_state(actor, QMAJIK_CREATURE_CASTING);
    strcpy(message_buffer, cmd_cast_begin);
    strcat(message_buffer,
                cast_spell_definitions[
                    spell_record->kind & QMAJIK_MASTER_VARIANT_INDEX_MASK]
                    .name);
    write_message_line(message_buffer);
    play_sound_effect(QMAJIK_SOUND_RISING_COMPLEX);
    pending_event = allocate_event_record();
    pending_event->due_tick = actor->stored_moves;
    pending_event->callback = SPELL_CAST_COMPLETION_EVENT;
    pending_event->third_argument = spell_record;
    pending_event->integer_argument = cast_level;
    if (actor->pending_action.record != 0)
        free_event(actor->pending_action.record);
    actor->pending_action.record = pending_event;

succeeded:
    return 1;
}

#undef action_blocked_message
#undef menu_list_count
#undef minimum_action_value
#undef message_buffer
#undef special_field_lists
#undef cast_hero
#undef cast_map
#undef cast_spell_definitions
#undef cast_class_groups
#undef SPELL_REQUIRED_LEVEL
#undef SPELL_MANA_COST
#undef SPELL_ACTION_COST
/* ===== End inlined source: castcmd.c ===== */
/* ===== End inlined source: castsel.c ===== */
/* ===== Begin inlined source: cmduse.c ===== */
/* Use-item command built into the historical C1721 segment. */
/* Player-command item-use dispatcher. */
#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMMAND_SYSTEM
/* ===== Begin inlined source: useitem.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
#include "events.h"
/*
 * Byte-exact Turbo C recovery of MAJIK+0x1E9F1 (25F8:0B71).
 *
 * Selects an adjacent target and dispatches an item's actor, ground-object,
 * or empty-cell action through the game's definition-driven handler table.
 */

#define atol qmajik_unused_atol
#include <stdlib.h>
#undef atol

typedef int (far *item_handler)();
typedef int (far *pending_handler)();

enum item_action_layout {
    ITEM_ACTION_RECORD_KIND_OFFSET = 8,
    ITEM_ACTION_RECORD_HANDLER_OFFSET = 10,
    ITEM_ACTION_RECORD_SUBJECT_OFFSET = 14,
    ITEM_ACTION_RECORD_FLAGS_OFFSET = 16,
    ITEM_ACTION_RECORD_MAGNITUDE_OFFSET = 18,
    ITEM_ACTION_RECORD_CONTENTS_OFFSET = 20,
    ITEM_ACTION_COMMAND_OFFSET = 32,
    ITEM_ACTION_STORED_MOVES_OFFSET = 36,
    ITEM_ACTION_ACTOR_ROW_OFFSET = 43,
    ITEM_ACTION_ACTOR_COLUMN_OFFSET = 44,
    ITEM_ACTION_ACTOR_STATE_OFFSET = 45,
    ITEM_ACTION_ACTOR_GLYPH_OFFSET = 46,
    ITEM_ACTION_ACTOR_MODES_OFFSET = 48,
    ITEM_ACTION_OBJECT_ROW_OFFSET = 13,
    ITEM_ACTION_OBJECT_COLUMN_OFFSET = 14,
    ITEM_ACTION_OBJECT_FLAGS_OFFSET = 16,
    ITEM_ACTION_COMMAND_MAGNITUDE_OFFSET = 26,
    ITEM_ACTION_VARIANT_NAME_OFFSET = 5,
    ITEM_ACTION_ACTOR_HANDLER_OFFSET = 17,
    ITEM_ACTION_OBJECT_HANDLER_OFFSET = 15,
    ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET = 19
};

enum item_action_grid_part {
    ITEM_ACTION_FLOOR_GRID_PART = 0,
    ITEM_ACTION_ACTOR_GRID_PART = 2
};

enum item_action_rule {
    ITEM_ACTION_ADJACENT_DISTANCE = 1,
    ITEM_ACTION_ESCAPE_KEY = 27,
    ITEM_ACTION_TARGETING_MODE = 4,
    ITEM_ACTION_RECORD_HUNTING_STATE = 1,
    ITEM_ACTION_MENU_COUNT_OFFSET = 3780,
    ITEM_ACTION_PENDING_COMMAND_MESSAGE_OFFSET = 455,
    ITEM_ACTION_PENDING_SUBJECT_MESSAGE_OFFSET = 460,
    ITEM_ACTION_INVALID_ACTOR_MESSAGE = 9695,
    ITEM_ACTION_CURRENT_ACTOR_MESSAGE = 9701,
    ITEM_ACTION_SELECTION_FAILED_MESSAGE = 9713,
    ITEM_ACTION_INVALID_TARGET_MESSAGE = 9721,
    ITEM_ACTION_BLOCKED_MESSAGE = 9745,
    ITEM_ACTION_MISSING_HANDLER_MESSAGE = 9797,
    ITEM_ACTION_NO_OBJECT_MESSAGE = 9843,
    ITEM_ACTION_ALLOCATION_MESSAGE = 9866,
    ITEM_ACTION_CLONE_MESSAGE = 9871
};

#define ITEM_ACTIONS_BLOCKED_MODE 0x20

#define LONG_AT(pointer, offset) \
    (*(volatile long far *)((char far *)(pointer) + (offset)))
/* Word of the 33-byte master variant entry (table at 0x4CA50). */
#define DEF_WORD(index, offset) \
    (*(int near *)((char near *)dispatch_item_definitions + \
                   (unsigned)(index) * QMAJIK_ITEM_VARIANT_BYTES + (offset)))
/* List head stored for the square's slot: grid entry part 0 = floor
   list, part 2 = creature list (row stride 400, entry 8 bytes). */
#define CELL_ADDRESS(table, row, column, part) \
    LONG_AT((table), (unsigned)QMAJIK_WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * QMAJIK_GRID_ROW_BYTES + \
        (unsigned)(column) * QMAJIK_GRID_ENTRY_BYTES, (part)) * \
            QMAJIK_FAR_POINTER_BYTES)
#define CELL_POINTER(table, row, column, part) \
    QMAJIK_FAR_AT((table), (unsigned)QMAJIK_WORD_AT( \
        (char far *)world_grid + (unsigned)(row) * QMAJIK_GRID_ROW_BYTES + \
        (unsigned)(column) * QMAJIK_GRID_ENTRY_BYTES, (part)) * \
            QMAJIK_FAR_POINTER_BYTES)

extern int object_selection_state;
extern unsigned char far menu_display_data;
#define object_selection_state (*(int far *)(&menu_display_data + ITEM_ACTION_MENU_COUNT_OFFSET))

extern unsigned char floor_list_table;
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define current_actor \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The 100x50 grid pointer (DGROUP+0x108, 0x40678). */
#define world_grid \
    (*(char far * near *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
/* Floor-list table pointer (0x40ACA) and creature-list table pointer
   (0x40ACE). */
#define map_object_heads (*(char far * near *)&floor_list_table)
#define map_actor_heads \
    (*(char far * near *)(&floor_list_table + QMAJIK_FAR_POINTER_BYTES))


typedef qmajik_actor pending_entity;

/* Contextual name for the canonical effect/item subject record. */
typedef qmajik_effect_record pending_subject;

/* Pool-record view: the queued command; its tag/strength words at
   +0x0e hold the subject pointer, +0x1a the magnitude to run with. */
typedef qmajik_event_record pending_command;

/* Game-state block view; only the hero pointer is read. */

extern unsigned char master_variant_table_end;
#define pending_hero \
    (*(pending_entity far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* The master variant table at 0x4CA50 (stride 0x21; +5 holds the
   variant's display-name pointer) and the handler table at 0x4E121. */
#define pending_definitions \
    ((char far *)(&master_variant_table_end - QMAJIK_MASTER_VARIANT_TABLE_BACK_OFFSET))
#define pending_handlers \
    ((pending_handler far *)(&master_variant_table_end + QMAJIK_MASTER_HANDLER_TABLE_OFFSET))

union pending_pointer {
    unsigned long address;
    char far *pointer;
};

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM

/* Run a creature's queued command: announce the subject's variant name,
   swap the command's magnitude into the subject, call the subject's
   handler, restore the magnitude, and -- unless the creature is gone --
   advance its banked credit, set it hunting, and recycle the command. */
int apply_entity_pending_command(pending_entity far *entity)
{
    union pending_pointer subject;
    union pending_pointer command;
    register int saved_magnitude;

    if ((command.address = LONG_AT(entity, ITEM_ACTION_COMMAND_OFFSET)) == 0)
        report_cell_group_failure(cmd_pending_missing_command);

    if ((subject.address = LONG_AT(
             command.pointer, ITEM_ACTION_RECORD_SUBJECT_OFFSET)) == 0)
        report_cell_group_failure(cmd_pending_missing_subject);

    saved_magnitude = QMAJIK_WORD_AT(subject.pointer,
                              ITEM_ACTION_RECORD_MAGNITUDE_OFFSET);
    if (QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_HANDLER_OFFSET) != 0) {
        refresh_actor_view_edges(pending_hero);
        play_sound_effect(QMAJIK_SOUND_SWEEP_DOUBLE);
        write_message_line(*(char far * far *)(pending_definitions +
            (unsigned)(QMAJIK_WORD_AT(subject.pointer,
                               ITEM_ACTION_RECORD_KIND_OFFSET) &
                       QMAJIK_MASTER_VARIANT_INDEX_MASK) *
                QMAJIK_ITEM_VARIANT_BYTES + ITEM_ACTION_VARIANT_NAME_OFFSET));
        QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_MAGNITUDE_OFFSET) =
            QMAJIK_WORD_AT(command.pointer, ITEM_ACTION_COMMAND_MAGNITUDE_OFFSET);
        pending_handlers[QMAJIK_WORD_AT(subject.pointer,
                                 ITEM_ACTION_RECORD_HANDLER_OFFSET)](
            entity, subject.pointer);
        QMAJIK_WORD_AT(subject.pointer, ITEM_ACTION_RECORD_MAGNITUDE_OFFSET) =
            saved_magnitude;
    }

    if ((entity->state_flags & QMAJIK_CREATURE_GONE) == 0) {
        refresh_creature_panel(pending_hero);
        entity->stored_moves++;
        set_record_state(entity, ITEM_ACTION_RECORD_HUNTING_STATE);
        entity->pending_action.record = 0;
        free_event((pending_command far *)command.pointer);
    }
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_TYPE_SYSTEM
#include "typeview.h"
#define dispatch_item_definitions ((char near *)QMAJIK_TYPE_BYTES)
#define dispatch_item_handlers ((item_handler near *)(QMAJIK_TYPE_BYTES + QMAJIK_TYPE_HANDLER_TABLE_OFFSET))
#define invalid_actor_message ((char near *)ITEM_ACTION_INVALID_ACTOR_MESSAGE)
#define current_actor_message ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#define invalid_target_message ((char near *)ITEM_ACTION_INVALID_TARGET_MESSAGE)
#define retry_action_message ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)
#define selection_failed_message ((char near *)ITEM_ACTION_SELECTION_FAILED_MESSAGE)
#define blocked_action_message ((char near *)ITEM_ACTION_BLOCKED_MESSAGE)
#define missing_action_message ((char near *)ITEM_ACTION_MISSING_HANDLER_MESSAGE)
#define no_object_message ((char near *)ITEM_ACTION_NO_OBJECT_MESSAGE)
#define allocation_message ((char near *)ITEM_ACTION_ALLOCATION_MESSAGE)
#define clone_message ((char near *)ITEM_ACTION_CLONE_MESSAGE)
#define selection_prompt ((char near *)ITEM_ACTION_CURRENT_ACTOR_MESSAGE)


/* Aim an item at an adjacent square and run its master-variant handlers
   (entry words +0x11 on the creature there, +0x0f on what lies there,
   +0x13 for the square itself); the hero gets a floor-or-equipment
   prompt ('f'/'e', escape cancels) and pile/inventory selection menus.
   Non-hero actors are charged a move's banked credit on success. */
int dispatch_item_action(char far *actor, char far *item)
{
    char far *cell_object;
    long cell_actor;
    int far *row_address;
    int far *column_address;
    int row;
    int column;
    int action;
    register int variant_index;
    register int handler_result;

    if (actor == 0) {
        write_message_line(invalid_actor_message);
        goto failed;
    }

    handler_result = 0;
choose_target:
    if (actor == current_actor)
        write_message_line(current_actor_message);
    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (actor == current_actor)
        adjust_scrolling_view(QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET),
                              QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET),
                              0, ITEM_ACTION_TARGETING_MODE,
                              QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_GLYPH_OFFSET));
    if (!resolve_record_position(actor, row_address, column_address)) {
        if (actor != current_actor)
            goto failed;
selection_failure:
        write_message_line(selection_failed_message);
        goto failed;
    }

    if (actor != current_actor) {
        if (abs(row - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET)) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
        if (abs(column - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET)) >
                ITEM_ACTION_ADJACENT_DISTANCE) {
            write_message_line(invalid_target_message);
            goto failed;
        }
    }
    if (abs(row - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_ROW_OFFSET)) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;
    if (abs(column - QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET)) >
            ITEM_ACTION_ADJACENT_DISTANCE)
        goto choose_target;

    variant_index = QMAJIK_WORD_AT(item, ITEM_ACTION_RECORD_KIND_OFFSET) &
        QMAJIK_MASTER_VARIANT_INDEX_MASK;
    if (DEF_WORD(variant_index, ITEM_ACTION_ACTOR_HANDLER_OFFSET) != 0) {
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column,
                                       ITEM_ACTION_ACTOR_GRID_PART)) == 0)
            goto no_actor_handler;
        handler_result = dispatch_item_handlers[
            DEF_WORD(variant_index, ITEM_ACTION_ACTOR_HANDLER_OFFSET)](
                cell_actor, item);
        if (actor == current_actor)
            goto succeeded;
        if (handler_result != 0)
            QMAJIK_WORD_AT(actor, ITEM_ACTION_STORED_MOVES_OFFSET) +=
                pace_after_effects(actor);
        goto return_result;
    }

no_actor_handler:
    if (DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET) != 0) {
      if (actor != current_actor) {
        if ((cell_object = (char far *)CELL_ADDRESS(
                 map_object_heads, row, column,
                 ITEM_ACTION_FLOOR_GRID_PART)) != 0)
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
        else if (DEF_WORD(variant_index,
                          ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index,
                         ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                    item, row, column);
        if (handler_result == 0)
            goto failed;
        goto charge_turn;
      } else {
        action = 0;
        if ((cell_actor = CELL_ADDRESS(map_actor_heads, row, column,
                                       ITEM_ACTION_ACTOR_GRID_PART)) !=
            (long)current_actor)
            action = 'f';

prompt_action:
        while (action != 'f' && action != 'e') {
            write_message_line(blocked_action_message);
            action = getch();
            if (action == ITEM_ACTION_ESCAPE_KEY)
                goto failed;
        }

        if (action == 'f') {
            if (QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_MODES_OFFSET) &
                    ITEM_ACTIONS_BLOCKED_MODE)
                goto blocked;
            cell_object = CELL_POINTER(map_object_heads, row, column,
                                       ITEM_ACTION_FLOOR_GRID_PART);
            if (cell_object == 0) {
                if (DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
                    handler_result = dispatch_item_handlers[
                        DEF_WORD(variant_index,
                                 ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                            item, row, column);
                if (handler_result != 0)
                    goto failed;
                goto no_object;
            }

            if (count_link_groups((struct flagged_link far *)cell_object) != 1) {
                clear_screen_entries();
                while (cell_object != 0) {
                    if (!(QMAJIK_WORD_AT(cell_object, ITEM_ACTION_OBJECT_FLAGS_OFFSET) &
                          QMAJIK_ITEM_IN_PILE)) {
                        if (find_record_by_kind(
                                *(long far *)((char far *)cell_object +
                                    ITEM_ACTION_RECORD_CONTENTS_OFFSET),
                                QMAJIK_EFFECT_CONCEALED_ITEM) == 0)
                            add_text_list_entry(cell_object, (char far *)0);
                    }
                    while (cell_object != 0 &&
                           (QMAJIK_WORD_AT(cell_object,
                                    ITEM_ACTION_OBJECT_FLAGS_OFFSET) &
                            QMAJIK_ITEM_CHAINED))
                        cell_object = QMAJIK_FAR_AT(cell_object, 0);
                    if (cell_object != 0)
                        cell_object = QMAJIK_FAR_AT(cell_object, 0);
                }
                if (object_selection_state == 0 &&
                    DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) == 0)
                    goto no_object;
                goto acquire_object;
no_object:
                write_message_line(no_object_message);
                goto failed;
acquire_object:
                cell_object = select_menu_list_record(selection_prompt, 0);
                if (cell_object == 0) {
                    write_message_line(allocation_message);
                    goto failed;
                }
            }
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
return_result:
            return handler_result;
        }

        clear_screen_entries();
        draw_actor_inventory((char far *)cell_actor, 0);
        cell_object = select_menu_list_record(selection_prompt, 0);
        if (object_selection_state == 0) {
            write_message_line(clone_message);
        } else if (cell_object == 0) {
            if (DEF_WORD(variant_index,
                         ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
                handler_result = dispatch_item_handlers[
                    DEF_WORD(variant_index,
                             ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                        item, row, column);
            if (handler_result != 0)
                goto failed;
            goto selection_failure;
        } else {
            QMAJIK_BYTE_AT(cell_object, ITEM_ACTION_OBJECT_ROW_OFFSET) =
                QMAJIK_BYTE_AT(cell_actor, ITEM_ACTION_ACTOR_ROW_OFFSET);
            QMAJIK_BYTE_AT(cell_object, ITEM_ACTION_OBJECT_COLUMN_OFFSET) =
                QMAJIK_BYTE_AT(cell_actor, ITEM_ACTION_ACTOR_COLUMN_OFFSET);
            handler_result = dispatch_item_handlers[
                DEF_WORD(variant_index, ITEM_ACTION_OBJECT_HANDLER_OFFSET)](
                    cell_object, item);
            goto succeeded;
        }
        goto failed;
      }
    }

    if ((QMAJIK_BYTE_AT(actor, ITEM_ACTION_ACTOR_MODES_OFFSET) &
         ITEM_ACTIONS_BLOCKED_MODE) && actor == current_actor) {
blocked:
        write_message_line(missing_action_message);
failed:
        return 0;
    }
    if (DEF_WORD(variant_index, ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET) != 0)
        dispatch_item_handlers[
            DEF_WORD(variant_index, ITEM_ACTION_EMPTY_CELL_HANDLER_OFFSET)](
                item, row, column);
    if (actor == current_actor)
        goto succeeded;

charge_turn:
    QMAJIK_WORD_AT(actor, ITEM_ACTION_STORED_MOVES_OFFSET) +=
        pace_after_effects(actor);
succeeded:
    return 1;
}
#endif

#undef object_selection_state
#undef pending_handlers
#undef pending_definitions
#undef pending_hero
#undef map_actor_heads
#undef map_object_heads
#undef world_grid
#undef current_actor
/* ===== End inlined source: useitem.c ===== */
/* ===== End inlined source: cmduse.c ===== */
#undef QMAJIK_PART
#undef QMAJIK_SEGMENT
/* ===== Begin inlined source: dircmds.c ===== */
/* Direction-driven command group. Recovered from MAJIK.EXE. */


/* ===== Begin inlined source: dirpick.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Actor direction selection recovered from MAJIK.EXE. */

enum direction_message_offset {
    DIRECTION_CANCEL_MESSAGE_OFFSET = 370,
    DIRECTION_PROMPT_MESSAGE_OFFSET = 465,
    DIRECTION_INVALID_MESSAGE_OFFSET = 482
};

/* +0x143: the hero far pointer (0x4_06B3). */
#define current_actor \
    (*(qmajik_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_HERO_POINTER_OFFSET))
/* +0x114/+0x116: the map corner the view shows (0x4_0684/0x4_0686). */
#define viewport_row (*(int far *)(QMAJIK_GAME_DATA_BASE + 276U))
#define viewport_column (*(int far *)(QMAJIK_GAME_DATA_BASE + 278U))



/* Pick a numpad-style direction (1..9, 5 excluded) for an action: a
   monster aims at its quarry (the original passes the row delta for
   both arguments, so the column delta never weighs in) or wanders at
   random; the hero is prompted and answers with an arrow/corner key.
   Returns 0 when the hero presses escape. */
int choose_actor_direction(qmajik_actor far *actor)
{
    register int direction;

    if (actor != current_actor && actor->quarry != 0)
        return direction_from_delta(
            actor->row - actor->quarry->row,
            actor->row - actor->quarry->row);

    if (actor != current_actor) {
        do {
        } while ((direction = random_below(9)) == 5);
        return direction;
    }

    write_message_line(cmd_direction_prompt_message);
    gotoxy(
        actor->row - viewport_row + 1,
        actor->column - viewport_column + 1);

    direction = 0;
    for (;;) {
        direction = read_key_code();
        switch (direction) {
        case QMAJIK_KEY_ESCAPE:
            write_message_line(cmd_cast_aborted);
            goto cancelled;
        case QMAJIK_KEY_HOME:
            return 7;
        case QMAJIK_KEY_END:
            return 1;
        case QMAJIK_KEY_PAGE_UP:
            return 9;
        case QMAJIK_KEY_PAGE_DOWN:
            return 3;
        case QMAJIK_KEY_LEFT:
            return 4;
        case QMAJIK_KEY_RIGHT:
            return 6;
        case QMAJIK_KEY_UP:
            return 8;
        case QMAJIK_KEY_DOWN:
            return 2;
        default:
            write_message_line(cmd_direction_invalid_message);
            break;
        }
    }

cancelled:
    return 0;
}

#undef viewport_column
#undef viewport_row
#undef current_actor
/* ===== End inlined source: dirpick.c ===== */
/* ===== Begin inlined source: operate.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Adjacent-object operation command. Recovered from MAJIK.EXE. */
/* Lowercase-O open/close-adjacent-object action recovered from MAJIK.EXE. */

enum operate_message_offset {
    OPERATE_QUESTION_OFFSET = 204,
    OPERATE_FLYING_MESSAGE_OFFSET = 520,
    OPERATE_MONSTER_MESSAGE_OFFSET = 555,
    OPERATE_BOUNDS_MESSAGE_OFFSET = 582,
    OPERATE_NOTHING_CHOSEN_MESSAGE_OFFSET = 596,
    OPERATE_CLOSE_PREFIX_OFFSET = 611,
    OPERATE_BAD_KEY_MESSAGE_OFFSET = 621,
    OPERATE_OPEN_PREFIX_OFFSET = 641,
    OPERATE_NOTHING_MESSAGE_OFFSET = 650
};

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
extern char far shared_message_buffer[];
#define operate_column_delta ((int far *)(&movement_and_startup_data - 20))
#define operate_row_delta ((int far *)(&movement_and_startup_data))
#define operate_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define glyph_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + 4U))
#define message_buffer shared_message_buffer



/* The 'o' command: pick a direction, then walk the items on the chosen
   square offering to close whatever stands open (kind 0x53) or open
   whatever stands closed (kind 0x54); hidden items (kind 0x55) are
   passed over. With a single candidate no confirmation is asked. */
int operate_adjacent_object(qmajik_actor far *actor)
{
    int target_row;
    int target_column;
    qmajik_item far *item;
    register int key;               /* the direction, then the y/n answer */
    register int single_item;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_operate_flying);
        goto failed;
    }

    single_item = 0;
    key = choose_actor_direction(actor);
    if (key == 0)
        goto failed;

    target_row = actor->row + operate_row_delta[key];
    target_column = actor->column +
                    operate_column_delta[key];

    if (glyph_actor_lists[
            operate_map[target_row][target_column].creature] != 0) {
        write_message_line(cmd_operate_monster);
        actor->stored_moves += pace_after_effects(actor);
        goto succeeded;
    }
    if (position_in_bounds(target_row, target_column) != 0) {
        item = special_object_lists[
            operate_map[target_row][target_column].floor_list];
        if (item == 0) {
            write_message_line(cmd_operate_nothing_chosen);
            goto failed;
        }
    } else {
        write_message_line(cmd_operate_bounds);
        goto failed;
    }
    if (item->next == 0)
        single_item = 1;
    goto item_condition;

item_loop:
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CONCEALED_ITEM) != 0)
        goto next_item;
    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CONTAINER) != 0) {
        if (single_item == 0) {
            strcpy(message_buffer, cmd_operate_close);
            strcat(message_buffer, format_item_display_name(item));
            strcat(message_buffer, cmd_operate_question);
            write_message_line(message_buffer);
            while ((key = getch()) != 'y' && key != 'n')
                write_message_line(cmd_operate_bad_key);
        }
        if (key == 'y' || single_item != 0) {
            close_special_object(actor, item);
            goto succeeded;
        }
        goto next_item;
    }

    if (find_record_by_kind(item->effects, QMAJIK_EFFECT_CLOSED_CONTAINER) == 0)
        goto next_item;
    if (single_item == 0) {
        strcpy(message_buffer, cmd_operate_open);
        strcat(message_buffer, format_item_display_name(item));
        strcat(message_buffer, cmd_operate_question);
        write_message_line(message_buffer);
        while ((key = getch()) != 'y' && key != 'n')
            write_message_line(cmd_operate_bad_key);
    }
    if (key == 'y' || single_item != 0) {
        open_locked_object(actor, item);
        goto succeeded;
    } else
        goto next_item;

succeeded:
    return 1;

next_item:
    item = item->next;
item_condition:
    if (item != 0)
        goto item_loop;
    write_message_line(cmd_operate_nothing);
failed:
    return 0;
}

#undef message_buffer
#undef glyph_actor_lists
#undef special_object_lists
#undef operate_map
#undef operate_row_delta
#undef operate_column_delta
/* ===== End inlined source: operate.c ===== */
#undef special_object_lists
#undef special_shared
/* ===== Begin inlined source: search.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Hidden-object search command. Recovered from MAJIK.EXE. */
/* S search-for-hidden-objects keyboard action recovered from MAJIK.EXE. */

enum search_message_offset {
    SEARCH_FOUND_MESSAGE_OFFSET = 669
};

/* One 8-byte grid entry (catalog 9). */
typedef qmajik_index_cell search_map_row[QMAJIK_MAP_COLUMNS];

/* One screen cell: glyph plus change/seen flag bits. */
typedef struct qmajik_display_cell search_visibility_row[QMAJIK_MAP_COLUMNS];

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define search_column_delta ((int far *)(&movement_and_startup_data - 20))
#define search_row_delta ((int far *)(&movement_and_startup_data))
#define search_map \
    (*(search_map_row far * far *)(QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define search_visibility \
    (*(search_visibility_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define glyph_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)



/* Roll agility plus intelligence, including their effect totals, against
   a percentage roll for each adjacent square. Success clears every
   concealed-item marker there and requests a redraw. Always costs a turn. */
int search_surroundings(qmajik_actor far *actor)
{
    qmajik_item far *object;
    qmajik_pool_record far *effect;
    int column;
    register int direction;
    register int row;

    for (direction = QMAJIK_DIRECTION_SOUTHWEST;
         direction < QMAJIK_DIRECTION_TABLE_ENTRIES; ++direction) {
        if (direction == QMAJIK_DIRECTION_CENTER)
            continue;
        row = actor->row + search_row_delta[direction];
        column = actor->column + search_column_delta[direction];
        if (position_in_bounds(row, column) != 0 &&
            (object = glyph_object_lists[
                search_map[row][column].floor_list]) != 0) {
            if (random_below(QMAJIK_PERCENT_ROLL_FACES) <
                total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                    actor->stats->base_stats[
                        QMAJIK_AGILITY_BASE_STAT_INDEX]) +
                total_actor_effect(actor, QMAJIK_TAG_INTELLIGENCE,
                    actor->stats->base_stats[
                        QMAJIK_INTELLIGENCE_BASE_STAT_INDEX])) {
                while (object != 0) {
                    effect = find_record_by_kind(
                        object->effects, QMAJIK_EFFECT_CONCEALED_ITEM);
                    if (effect != 0) {
                        effect->kind = 0;
                        effect->tag = 0;
                        write_message_line(cmd_search_found_message);
                        search_visibility[row][column].flags |=
                            QMAJIK_TERRAIN_CHANGED;
                    }
                    object = object->next;
                }
            }
        }
    }
    update_actor_rest(actor);
    return 1;
}

#undef glyph_object_lists
#undef search_visibility
#undef search_map
#undef search_row_delta
#undef search_column_delta
/* ===== End inlined source: search.c ===== */
/* ===== Begin inlined source: openlock.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Open-a-closed-object action (locks want a held key or picklock)
   recovered from MAJIK.EXE. */

enum open_lock_message_offset {
    OPEN_LOCK_MISSING_CLOSED_MESSAGE_OFFSET = 699,
    OPEN_LOCK_CONCEALED_MESSAGE_OFFSET = 703,
    OPEN_LOCK_LOCKED_MESSAGE_OFFSET = 717,
    OPEN_LOCK_KEY_USED_MESSAGE_OFFSET = 730,
    OPEN_LOCK_SUCCESS_MESSAGE_OFFSET = 759,
    OPEN_LOCK_FAILURE_MESSAGE_OFFSET = 774,
    OPEN_LOCK_PICK_USED_MESSAGE_OFFSET = 794,
    OPEN_LOCK_WRONG_PROFESSION_MESSAGE_OFFSET = 828,
    OPEN_LOCK_PLAYER_PREFIX_OFFSET = 864
};

enum lock_tool_variant {
    LOCK_TOOL_KEY_VARIANT = 0,
    LOCK_TOOL_PICK_VARIANT = 4
};

enum lock_picker_variant {
    LOCK_PICKER_ROGUE = 5,
    LOCK_PICKER_THIEF = 11,
    LOCK_PICKER_MASTER_THIEF = 13,
    LOCK_PICKER_ASSASSIN = 19
};

enum lock_open_rule {
    LOCK_OPEN_RECORD_MAGNITUDE = 1
};

/* One screen cell: glyph plus change/seen flag bits. */
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define open_lock_kind_tables \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Keys, picks and digging tools share this tool-kind definition. */
#define open_lock_tool_kind \
    (*(qmajik_item_kind far *) \
        (&item_definition_data + QMAJIK_TOOL_KIND_DATA_OFFSET))
#define open_lock_message_buffer shared_message_buffer



/* Open an adjacent closed object. A concealed object only earns
   "operate what?". A lock wants the tool kind in either hand: variant
   zero is the key and variant four the picklock. Picklocks are restricted
   to the four thief-line actor variants. Agility plus tool level must beat
   a percentage roll. Success removes the lock and changes the closed
   marker to an open-container marker. */
int open_locked_object(qmajik_actor far *actor, qmajik_item far *object)
{
    qmajik_pool_record far *closed_record;
    qmajik_pool_record far *lock_or_companion;
    qmajik_item far *tool;

    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    closed_record = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_CLOSED_CONTAINER);
    if (closed_record == 0) {
        write_message_line(cmd_open_lock_missing_closed);
        goto finish;
    }

    lock_or_companion = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_CONCEALED_ITEM);
    if (lock_or_companion != 0) {
        write_message_line(cmd_open_lock_concealed);
        goto finish;
    }

    any_effect_handles(object->effects, QMAJIK_TAG_POST_TRIGGER, actor);
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    lock_or_companion = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_LOCK);
    if (lock_or_companion != 0) {
        write_message_line(cmd_open_lock_locked);

        tool = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        if (tool != 0) {
            if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                    &open_lock_tool_kind ||
                tool->variant != LOCK_TOOL_KEY_VARIANT)
                tool = 0;
        }
        if (tool == 0) {
            tool = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
            if (tool != 0) {
                if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                        &open_lock_tool_kind ||
                    tool->variant != LOCK_TOOL_KEY_VARIANT)
                    tool = 0;
            }
        }
        if (tool != 0) {
            write_message_line(cmd_open_lock_key_used);
            goto calculate;
        }

        tool = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        if (tool != 0) {
            if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                    &open_lock_tool_kind ||
                tool->variant != LOCK_TOOL_PICK_VARIANT)
                tool = 0;
        }
        if (tool == 0) {
            tool = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
            if (tool != 0) {
                if (open_lock_kind_tables[tool->item_class] + tool->kind !=
                        &open_lock_tool_kind ||
                    tool->variant != LOCK_TOOL_PICK_VARIANT)
                    tool = 0;
            }
        }
        if (tool == 0)
            goto finish;

        write_message_line(cmd_open_lock_pick_used);

        if (actor->variant == LOCK_PICKER_THIEF ||
            actor->variant == LOCK_PICKER_MASTER_THIEF ||
            actor->variant == LOCK_PICKER_ASSASSIN ||
            actor->variant == LOCK_PICKER_ROGUE) {
calculate:
            if (total_actor_effect(
                    actor, QMAJIK_TAG_DEXTERITY,
                    actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]) +
                    tool->level > random_below(QMAJIK_PERCENT_ROLL_FACES)) {
                play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
                write_message_line(cmd_open_lock_success);
                detach_and_free_object_run(object, lock_or_companion);
                goto apply;
            }
            play_sound_effect(QMAJIK_SOUND_CRASH_LAYERED);
            write_message_line(cmd_open_lock_failure);
        } else {
            write_message_line(cmd_open_lock_wrong_profession);
        }
        goto finish;
    }

apply:
    if (shared_game_state.hero == actor) {
        strcpy(open_lock_message_buffer,
                           cmd_open_lock_player_prefix);
        strcat(open_lock_message_buffer,
                             format_item_display_name(object));
        write_message_line(open_lock_message_buffer);
    }
    detach_and_free_object_run(object, closed_record);
    closed_record = prepend_contents_record(
        object, QMAJIK_EFFECT_OPEN_CONTAINER, 0,
        LOCK_OPEN_RECORD_MAGNITUDE, 0, QMAJIK_HANDLER_NONE);
    lock_or_companion = find_record_by_kind(
        object->effects, QMAJIK_EFFECT_DOOR_GUARD);
    if (lock_or_companion != 0)
        detach_and_free_object_run(object, lock_or_companion);
    shared_game_state.screen_cells[object->row][object->column].flags |=
        QMAJIK_TERRAIN_CHANGED;

finish:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef open_lock_message_buffer
#undef open_lock_tool_kind
#undef open_lock_kind_tables
/* ===== End inlined source: openlock.c ===== */
/* ===== Begin inlined source: closeobj.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Close-object action and closed-door effect-chain construction recovered from MAJIK.EXE. */

enum close_door_rule {
    CLOSE_DOOR_MARKER_MAGNITUDE = 1,
    CLOSE_DOOR_OPERATE_HANDLER = 121,
    CLOSE_DOOR_GUARD_MAGNITUDE = 206
};

enum close_object_message_offset {
    CLOSE_OBJECT_MISSING_RECORD_MESSAGE_OFFSET = 877,
    CLOSE_OBJECT_MESSAGE_PREFIX_OFFSET = 881
};

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define close_display \
    shared_game_state.screen_cells
#define close_hero shared_game_state.hero
#define close_kind_tables \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* Three table entries denote the door kinds that need the full closed chain. */
#define door_kind_four \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FOUR_DATA_OFFSET))
#define door_kind_five \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_FIVE_DATA_OFFSET))
#define door_kind_six \
    (*(qmajik_item_kind far *) \
         (&item_definition_data + QMAJIK_DOOR_KIND_SIX_DATA_OFFSET))
#define close_message_buffer shared_message_buffer

/* Replace an open-container marker with a closed marker. Door items also
   receive an operate handler, a cell blocker, and a concealment guard;
   their screen cell is then marked for redraw. The hero gets a message,
   and every attempt consumes the actor's normal pace cost. */
int close_special_object(qmajik_actor far *actor,
                         qmajik_item far *object)
{
    qmajik_pool_record far *record;
    qmajik_pool_record far *created;

    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    record = find_record_by_kind(object->effects, QMAJIK_EFFECT_CONTAINER);
    if (record == 0) {
        write_message_line(cmd_missing_close_record_877);
        goto close_finished;
    }

    detach_and_free_object_run(object, record);
    created = prepend_contents_record(object, QMAJIK_EFFECT_CLOSED_CONTAINER,
                                      0, CLOSE_DOOR_MARKER_MAGNITUDE, 0, 0);

    if (close_kind_tables[object->item_class] + object->kind ==
            &door_kind_five ||
        close_kind_tables[object->item_class] + object->kind ==
            &door_kind_six ||
        close_kind_tables[object->item_class] + object->kind ==
            &door_kind_four) {
        created->flags = QMAJIK_RECORD_RUN_CONTINUES;
        record = make_record(QMAJIK_EFFECT_CLOSED_CONTAINER, 0,
                             CLOSE_DOOR_MARKER_MAGNITUDE,
                             QMAJIK_TAG_ON_OPERATE,
                             CLOSE_DOOR_OPERATE_HANDLER);
        insert_node_after(created, record);
        record->flags = QMAJIK_RECORD_RUN_CONTINUES;
        created = make_record(QMAJIK_EFFECT_BLOCKS_CELL, 0,
                              CLOSE_DOOR_MARKER_MAGNITUDE, 0, 0);
        insert_node_after(record, created);
        record = make_record(QMAJIK_EFFECT_DOOR_GUARD, 0,
                             CLOSE_DOOR_GUARD_MAGNITUDE,
                             QMAJIK_TAG_CONCEALED_ITEM, 0);
        insert_node_after(created, record);
        close_display[object->row][object->column].flags |=
            QMAJIK_TERRAIN_CHANGED;
    }

    if (close_hero == actor) {
        strcpy(close_message_buffer, cmd_close_message_prefix);
        strcat(close_message_buffer, format_item_display_name(object));
        write_message_line(close_message_buffer);
    }

close_finished:
    actor->stored_moves += pace_after_effects(actor);
    return 0;
}

#undef close_message_buffer
#undef door_kind_six
#undef door_kind_five
#undef door_kind_four
#undef close_kind_tables
#undef close_hero
#undef close_display
/* ===== End inlined source: closeobj.c ===== */
/* ===== Begin inlined source: eatcmd.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
#include "menus.h"
/* Food-consumption command. Recovered from MAJIK.EXE. */
/* Uppercase-E eat action recovered from MAJIK.EXE. */

enum eat_message_offset {
    EAT_MESSAGE_PREFIX_OFFSET = 895,
    EAT_NO_HANDS_MESSAGE_OFFSET = 907
};

extern char far shared_message_buffer[];
#define current_actor_record shared_game_state
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)
#define message_buffer shared_message_buffer


/* The 'E' command: eat something edible (descriptor-category mask
   0x4000) from the hands or pack. A stack decrements its quantity
   record (kind 10); a single item leaves the hand or pack and its
   whole chain is released. Either way the item's QMAJIK_TAG_ITEM_USE and 0x41c
   handlers run and one move is charged. */
int eat_item(qmajik_actor far *actor)
{
    qmajik_item far *item;
    qmajik_pool_record far *record;

    if (current_actor_record.hero == actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
    } else if (actor->equipment_slots != 0) {
        clear_screen_entries();
        item = notify_matching_items(actor, QMAJIK_CATEGORY_EDIBLE, 0);
        if (item != 0) {
            record = find_record_by_kind(item->effects,
                                         QMAJIK_EFFECT_QUANTITY);
            if (record == 0 || record->magnitude == 1) {
                if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item) {
                    unlink_actor_node(actor, item);
                    item->row = actor->row;
                    item->column = actor->column;
                }
                if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item)
                    actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
                if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                    actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_USE, item);
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_SHATTER, item);
                strcpy(message_buffer, cmd_eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                release_item_chain(item);
            } else {
                --record->magnitude;
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_USE, item);
                any_effect_handles(item->effects, QMAJIK_TAG_ITEM_SHATTER, item);
                strcpy(message_buffer, cmd_eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
            }
            actor->stored_moves += pace_after_effects(actor);
            return 1;
        }
    } else {
        write_message_line(cmd_eat_no_hands);
    }
    return 0;
}

#undef action_blocked_message
#undef message_buffer
#undef current_actor_record
/* ===== End inlined source: eatcmd.c ===== */
/* ===== Begin inlined source: bash.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Directional bash command. Recovered from MAJIK.EXE. */

enum bash_layout {
    BASH_SHARED_PREFIX_BYTES = 16,
    BASH_SHARED_IMAGE_STATE_BYTES = 208,
    BASH_SHARED_VIEW_EVENT_BYTES = 47,
    BASH_COLUMN_DELTA_BYTES = 20
};

enum bash_message_offset {
    BASH_FLYING_MESSAGE_OFFSET = 926,
    BASH_LEVITATED_MESSAGE_OFFSET = 951,
    BASH_TARGET_WITH_SHIELD_MESSAGE_OFFSET = 979,
    BASH_TARGET_MESSAGE_OFFSET = 1009,
    BASH_NOTHING_MESSAGE_OFFSET = 1022,
    BASH_PROMPT_OFFSET = 1038,
    BASH_WITH_SHIELD_MESSAGE_OFFSET = 1049,
    BASH_OUCH_MESSAGE_OFFSET = 1076,
    BASH_SELF_DEATH_MESSAGE_OFFSET = 1088,
    BASH_EXPLODES_MESSAGE_OFFSET = 1117,
    BASH_BREAK_LOCK_MESSAGE_OFFSET = 1143
};

enum bash_rule {
    BASH_CANCELLED_DIRECTION = 0,
    BASH_SHIELD_DAMAGE_ROLL = 8,
    BASH_UNARMED_DAMAGE_ROLL = 4,
    BASH_RECOIL_ROLL = 20,
    BASH_ACTOR_RECOIL_LIMIT = 3,
    BASH_OBJECT_RECOIL_LIMIT = 2,
    BASH_RECOIL_VARIANT_INDEX = 31,
    BASH_RECOIL_LEVEL_DIVISOR = 3,
    BASH_RECOIL_LEVEL_BONUS = 1,
    BASH_SELF_DAMAGE_ROLL = 20,
    BASH_SELF_DAMAGE_LIMIT = 4,
    BASH_SELF_DAMAGE_AMOUNT_ROLL = 3,
    BASH_LOCK_BREAK_ROLL = 20,
    BASH_LOCK_BREAK_LIMIT = 5,
    BASH_SINGLE_OBJECT_COUNT = 1,
    BASH_MOVE_COST_DIVISOR = 3,
    BASH_MOVE_COST_BONUS = 1,
    BASH_MENU_SHOW_INLINE_PROMPT = 0
};

enum bash_effect_identity {
    BASH_LOCK_EFFECT = 87
};

#define BASH_DESTROY_ANNOUNCE_SOURCE ((void far *)1L)

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define bash_column_delta \
    ((int far *)(&movement_and_startup_data - BASH_COLUMN_DELTA_BYTES))
#define bash_row_delta ((int far *)(&movement_and_startup_data))
#define bash_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define bash_display_map \
    (*(qmajik_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define special_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))



/* The 'B' command: bash the chosen direction. A creature there is
   attacked (d8 with an unbroken shield, else d4, with a 3-in-20 chance
   of a level-scaled recoil effect on either side). Otherwise a visible
   marker), uncontained object is chosen and battered: its quality
   drops by d8/d4, the basher may hurt himself, a lock may break, and a
   wrecked object explodes off the map. On-operate handlers
   run afterwards. */
int bash_direction(qmajik_actor far *actor)
{
    int target_column;
    qmajik_item far *selected_item;
    qmajik_item far *scan_item;
    qmajik_pool_record far *lock_record;
    qmajik_pool_record far *effect_record;
    qmajik_actor far *target_actor;
    register int direction_or_candidate_count; /* direction, then menu candidate count */
    register int target_row;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_bash_flying);
        goto bash_failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
        write_message_line(cmd_bash_levitated);
        goto bash_failed;
    }
    direction_or_candidate_count = choose_actor_direction(actor);
    if (direction_or_candidate_count == BASH_CANCELLED_DIRECTION)
        goto bash_failed;

    target_row = actor->row + bash_row_delta[direction_or_candidate_count];
    target_column =
        actor->column + bash_column_delta[direction_or_candidate_count];

    if ((target_actor = special_actor_lists[
             bash_map[target_row][target_column].creature]) != 0) {
        if (resolve_actor_attack(actor, target_actor) == 0)
            goto bash_succeeded;
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
        if (actor->equipment_slots != 0 &&
            (selected_item = actor->equipment_slots[
                 QMAJIK_SHIELD_ARM_SLOT]) != 0 &&
            find_record_by_kind(selected_item->effects,
                                QMAJIK_EFFECT_BROKEN_SHIELD) == 0) {
            write_message_line(cmd_bash_target_with_shield);
            intercept_damage_with_shield(
                actor, random_below(BASH_SHIELD_DAMAGE_ROLL));
            target_actor->stats->hit_points -=
                random_below(BASH_SHIELD_DAMAGE_ROLL);
        } else {
            write_message_line(cmd_bash_target);
            target_actor->stats->hit_points -=
                random_below(BASH_UNARMED_DAMAGE_ROLL);
            if (random_below(BASH_RECOIL_ROLL) <
                BASH_ACTOR_RECOIL_LIMIT) {
                effect_record = make_record(
                    QMAJIK_MASTER_VARIANT_MARK | BASH_RECOIL_VARIANT_INDEX,
                    0,
                    actor->level / BASH_RECOIL_LEVEL_DIVISOR +
                        BASH_RECOIL_LEVEL_BONUS,
                    0, 0);
                apply_definition_effect(actor, effect_record);
                free_record_chain(effect_record);
            }
        }
        if (random_below(BASH_RECOIL_ROLL) < BASH_ACTOR_RECOIL_LIMIT) {
            effect_record = make_record(
                QMAJIK_MASTER_VARIANT_MARK | BASH_RECOIL_VARIANT_INDEX,
                0,
                actor->level / BASH_RECOIL_LEVEL_DIVISOR +
                    BASH_RECOIL_LEVEL_BONUS,
                0, 0);
            apply_definition_effect(target_actor, effect_record);
            free_record_chain(effect_record);
        }
        if (target_actor->stats->hit_points < 0)
            destroy_actor(target_actor);
        goto bash_succeeded;
    }

    selected_item = special_object_lists[
        bash_map[target_row][target_column].floor_list];
    if (selected_item == 0)
        goto nothing_to_bash;

    direction_or_candidate_count = 0;
    clear_screen_entries();
    scan_item = selected_item;
    goto continue_object_scan;

scan_visible_object:
    if ((effect_record = find_record_by_kind(
             scan_item->effects, QMAJIK_EFFECT_CONCEALED_ITEM)) == 0 &&
        (scan_item->flags & QMAJIK_ITEM_IN_PILE) == 0) {
        ++direction_or_candidate_count;
        add_text_list_entry(scan_item, 0);
    }
    while (scan_item != 0 &&
           (scan_item->flags & QMAJIK_ITEM_CHAINED) != 0)
        scan_item = scan_item->next;
    if (scan_item != 0)
        scan_item = scan_item->next;

continue_object_scan:
    if (scan_item != 0)
        goto scan_visible_object;

    scan_item = selected_item;
    if (direction_or_candidate_count == BASH_SINGLE_OBJECT_COUNT)
        goto object_selected;
    selected_item = select_menu_list_record(
        cmd_bash_what, BASH_MENU_SHOW_INLINE_PROMPT);
    if (selected_item != 0)
        goto selected_object;

nothing_to_bash:
    write_message_line(cmd_bash_nothing);

bash_failed:
    return 0;

selected_object:
    scan_item = selected_item;

object_selected:
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
    if (actor->equipment_slots != 0 &&
        (scan_item = actor->equipment_slots[
             QMAJIK_SHIELD_ARM_SLOT]) != 0 &&
        find_record_by_kind(scan_item->effects,
                            QMAJIK_EFFECT_BROKEN_SHIELD) == 0) {
        write_message_line(cmd_bash_with_shield);
        intercept_damage_with_shield(
            actor, random_below(BASH_SHIELD_DAMAGE_ROLL));
        selected_item->quality -= random_below(BASH_SHIELD_DAMAGE_ROLL);
    } else {
        write_message_line(cmd_bash_target);
        selected_item->quality -= random_below(BASH_UNARMED_DAMAGE_ROLL);
        if (random_below(BASH_RECOIL_ROLL) < BASH_OBJECT_RECOIL_LIMIT) {
            effect_record = make_record(
                QMAJIK_MASTER_VARIANT_MARK | BASH_RECOIL_VARIANT_INDEX,
                0,
                actor->level / BASH_RECOIL_LEVEL_DIVISOR +
                    BASH_RECOIL_LEVEL_BONUS,
                0, 0);
            apply_definition_effect(actor, effect_record);
            free_record_chain(effect_record);
        }
        if (random_below(BASH_SELF_DAMAGE_ROLL) < BASH_SELF_DAMAGE_LIMIT) {
            write_message_line(cmd_bash_ouch);
            actor->stats->hit_points -=
                random_below(BASH_SELF_DAMAGE_AMOUNT_ROLL);
            if (actor->stats->hit_points < 0) {
                write_message_line(cmd_bash_self_death);
                destroy_actor(actor);
                goto action_done;
            }
        }
    }

    if (selected_item->quality < 0) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(cmd_bash_explodes);
        bash_display_map[selected_item->row][selected_item->column]
            .flags |= QMAJIK_TERRAIN_CHANGED;
        remove_actor_record(selected_item, BASH_DESTROY_ANNOUNCE_SOURCE);
    }

    if ((lock_record = find_record_by_kind(
             selected_item->effects, BASH_LOCK_EFFECT)) != 0 &&
        random_below(BASH_LOCK_BREAK_ROLL) < BASH_LOCK_BREAK_LIMIT) {
        play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
        write_message_line(cmd_bash_break_lock);
        detach_and_free_object_run(selected_item, lock_record);
    }
    run_tag_items(selected_item, QMAJIK_TAG_ON_OPERATE);

bash_succeeded:
    actor->stored_moves += pace_after_effects(actor) /
                               BASH_MOVE_COST_DIVISOR +
                           BASH_MOVE_COST_BONUS;

action_done:
    return 1;
}

#undef special_actor_lists
#undef special_object_lists
#undef bash_display_map
#undef bash_map
#undef bash_row_delta
#undef bash_column_delta
/* ===== End inlined source: bash.c ===== */
#undef special_actor_lists
#undef special_object_lists
#undef special_shared
/* ===== Begin inlined source: kickcmd.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Directional kick command. Recovered from MAJIK.EXE. */

enum kick_layout {
    KICK_STATE_PREFIX_BYTES = 16,
    KICK_IMAGE_STATE_BYTES = 208,
    KICK_VIEW_EVENT_BYTES = 47
};

#define KICK_COLUMN_DELTA_BYTES 20
#define KICK_ACTOR_LIST_POINTER_OFFSET 4U
#define KICK_DESTROY_SOURCE ((void far *)1L)

enum kick_message_offset {
    KICK_ACTION_BLOCKED_MENU_OFFSET = 20,
    KICK_EXPLODES_TEXT_OFFSET = 1117,
    KICK_BREAK_LOCK_TEXT_OFFSET = 1143,
    KICK_FLYING_TEXT_OFFSET = 1163,
    KICK_MONSTER_TEXT_OFFSET = 1193,
    KICK_OFF_BALANCE_TEXT_OFFSET = 1214,
    KICK_NOTHING_TEXT_OFFSET = 1234,
    KICK_PROMPT_OFFSET = 1250,
    KICK_OBJECT_TEXT_OFFSET = 1261,
    KICK_OUCH_TEXT_OFFSET = 1274,
    KICK_SELF_DEATH_TEXT_OFFSET = 1283
};

enum kick_rule {
    KICK_DAMAGE_ROLL_FACES = 4,
    KICK_MONSTER_BALANCE_ROLL_FACES = 20,
    KICK_MONSTER_BALANCE_ROLL_UNDER = 2,
    KICK_MOVE_BALANCE_ROLL_FACES = 20,
    KICK_MOVE_BALANCE_ROLL_UNDER = 3,
    KICK_SELF_HIT_ROLL_FACES = 20,
    KICK_SELF_HIT_ROLL_UNDER = 4,
    KICK_SELF_DAMAGE_ROLL_FACES = 3,
    KICK_ITEM_DAMAGE_ROLL_FACES = 4,
    KICK_LOCK_EFFECT_KIND = 87,
    KICK_LOCK_BREAK_ROLL_FACES = 20,
    KICK_LOCK_BREAK_ROLL_UNDER = 5,
    KICK_ACTION_COST_DIVISOR = 3,
    KICK_ACTION_COST_BASE = 1,
    KICK_SINGLE_CANDIDATE = 1
};

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define kick_column_delta \
    ((int far *)(&movement_and_startup_data - KICK_COLUMN_DELTA_BYTES))
#define kick_row_delta ((int far *)(&movement_and_startup_data))
#define kick_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define kick_display_map \
    (*(qmajik_display_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_TERRAIN_POINTER_OFFSET))
#define kick_hero shared_game_state.hero
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define special_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + KICK_ACTOR_LIST_POINTER_OFFSET))
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message \
    (*(char far * far *)(&menu_display_data + \
                         KICK_ACTION_BLOCKED_MENU_OFFSET))



/* The 'K' command: kick the chosen direction. A creature there takes
   d4 and may die; otherwise a visible, uncontained object is chosen,
   detached from its square and sent sliding along the kick direction
   (start_item_flight carries it toward the map edge). The kicker
   may lose his balance or hurt himself, the object loses d4 quality
   (gone when negative, with an explosion), a lock (kind 0x57) may
   break, and tag 0x3ed handlers run afterwards. */
int kick_direction(qmajik_actor far *actor)
{
    int target_row;
    int target_column;
    qmajik_item far *kicked_item;
    qmajik_item far *item_cursor;
    qmajik_pool_record far *lock_record;
    qmajik_actor far *target_actor;
    register int direction_or_candidate_count; /* direction, then menu candidate count */
    register int kick_direction_index;

    if (actor == kick_hero &&
        (actor->modes & QMAJIK_CREATURE_CASTING) != 0) {
        write_message_line(action_blocked_message);
        goto kick_failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_kick_flying);
        goto kick_failed;
    }

    direction_or_candidate_count = choose_actor_direction(actor);
    kick_direction_index = direction_or_candidate_count;
    if (direction_or_candidate_count == 0)
        goto kick_failed;
    target_row = actor->row + kick_row_delta[direction_or_candidate_count];
    target_column =
        actor->column + kick_column_delta[direction_or_candidate_count];

    if ((target_actor = special_actor_lists[
             kick_map[target_row][target_column].creature]) != 0) {
        if (resolve_actor_attack(actor, target_actor) == 0)
            goto kick_succeeded;
        write_message_line(cmd_kick_monster);
        play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
        target_actor->stats->hit_points -=
            random_below(KICK_DAMAGE_ROLL_FACES);
        if (target_actor->stats->hit_points < 0)
            destroy_actor(target_actor);
        if (random_below(KICK_MONSTER_BALANCE_ROLL_FACES) <
            KICK_MONSTER_BALANCE_ROLL_UNDER) {
            write_message_line(cmd_kick_off_balance);
            actor->stored_moves += pace_after_effects(actor);
        }
        goto kick_succeeded;
    }

    kicked_item = special_object_lists[
        kick_map[target_row][target_column].floor_list];
    if (kicked_item == 0)
        goto nothing_to_kick;

    direction_or_candidate_count = 0;
    clear_screen_entries();
    item_cursor = kicked_item;
    goto continue_item_scan;

scan_item_candidate:
    if (find_record_by_kind(item_cursor->effects,
                            QMAJIK_EFFECT_CONCEALED_ITEM) == 0 &&
        (item_cursor->flags & QMAJIK_ITEM_IN_PILE) == 0) {
        ++direction_or_candidate_count;
        add_text_list_entry(item_cursor, 0);
    }
    while (item_cursor != 0 &&
           (item_cursor->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
        item_cursor = item_cursor->next;
    if (item_cursor != 0)
        item_cursor = item_cursor->next;

continue_item_scan:
    if (item_cursor != 0)
        goto scan_item_candidate;

    if (direction_or_candidate_count == KICK_SINGLE_CANDIDATE)
        goto kick_selected_item;
    kicked_item = select_menu_list_record(cmd_kick_what, 0);
    if (kicked_item != 0)
        goto kick_selected_item;

nothing_to_kick:
    write_message_line(cmd_kick_nothing);

kick_failed:
    return 0;

kick_selected_item:
    play_sound_effect(QMAJIK_SOUND_ALTERNATING_NOISE);
    write_message_line(cmd_kick_object);
    detach_object_chain(kicked_item);
    kicked_item->row = (unsigned char)target_row;
    kicked_item->column = (unsigned char)target_column;
    direction_or_candidate_count = 0;
    while (position_in_bounds(target_row, target_column) != 0) {
        target_row += kick_row_delta[kick_direction_index];
        target_column +=
            kick_column_delta[kick_direction_index];
    }
    start_item_flight(actor, kicked_item, target_row, target_column);

    if (random_below(KICK_MOVE_BALANCE_ROLL_FACES) <
        KICK_MOVE_BALANCE_ROLL_UNDER) {
        write_message_line(cmd_kick_off_balance);
        actor->stored_moves += pace_after_effects(actor);
    }
    if (random_below(KICK_SELF_HIT_ROLL_FACES) <
        KICK_SELF_HIT_ROLL_UNDER) {
        write_message_line(cmd_kick_ouch);
        actor->stats->hit_points -= random_below(KICK_SELF_DAMAGE_ROLL_FACES);
        if (actor->stats->hit_points < 0) {
            write_message_line(cmd_kick_self_death);
            destroy_actor(actor);
            goto action_done;
        }
    }

    kicked_item->quality -= random_below(KICK_ITEM_DAMAGE_ROLL_FACES);
    if (kicked_item->quality < 0) {
        play_sound_effect(QMAJIK_SOUND_CRACKLE_DESCENDING);
        write_message_line(cmd_bash_explodes);
        kick_display_map[kicked_item->row][kicked_item->column]
            .flags |= QMAJIK_TERRAIN_CHANGED;
        remove_actor_record(kicked_item, KICK_DESTROY_SOURCE);
        goto kick_succeeded;
    }

    if ((lock_record = find_record_by_kind(
             kicked_item->effects, KICK_LOCK_EFFECT_KIND)) != 0 &&
        random_below(KICK_LOCK_BREAK_ROLL_FACES) <
            KICK_LOCK_BREAK_ROLL_UNDER) {
        play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
        write_message_line(cmd_bash_break_lock);
        detach_and_free_object_run(kicked_item, lock_record);
    }
    run_tag_items(kicked_item, QMAJIK_TAG_ON_OPERATE);

kick_succeeded:
    actor->stored_moves +=
        pace_after_effects(actor) / KICK_ACTION_COST_DIVISOR +
        KICK_ACTION_COST_BASE;

action_done:
    return 1;
}

#undef action_blocked_message
#undef special_actor_lists
#undef special_object_lists
#undef kick_hero
#undef kick_display_map
#undef kick_map
#undef kick_row_delta
#undef kick_column_delta
/* ===== End inlined source: kickcmd.c ===== */
#undef special_actor_lists
#undef special_object_lists
#undef special_shared
/* ===== Begin inlined source: examine.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "items.h"
#include "gstate.h"
#include "menus.h"
/* Map-cell examination command. Recovered from MAJIK.EXE. */

enum examine_rule {
    EXAMINE_CONFUSION_DELAY_ROLL = 15,
    EXAMINE_HUNGER_THRESHOLD = 100,
    EXAMINE_CGA_COLOUR_VIDEO_CLASS = 2,
    EXAMINE_SINGLE_ITEM_COUNT = 1,
    EXAMINE_MENU_PROMPT_SILENT = 1
};

enum examine_floor_glyph {
    EXAMINE_FLOOR_GLYPH_FIRST = 242,
    EXAMINE_FLOOR_GLYPH_SECOND = 243,
    EXAMINE_FLOOR_GLYPH_THIRD = 244,
    EXAMINE_FLOOR_GLYPH_FOURTH = 245
};

enum examine_message_offset {
    EXAMINE_DARKNESS_MESSAGE_OFFSET = 1312,
    EXAMINE_CANNOT_SEE_MESSAGE_OFFSET = 1353,
    EXAMINE_BLIND_MESSAGE_OFFSET = 1387,
    EXAMINE_COLOURS_MESSAGE_OFFSET = 1402,
    EXAMINE_ACTOR_PREFIX_OFFSET = 1445,
    EXAMINE_TAME_PREFIX_OFFSET = 1456,
    EXAMINE_LOOKS_PREFIX_OFFSET = 1462,
    EXAMINE_STUNNED_MESSAGE_OFFSET = 1472,
    EXAMINE_BLINDED_MESSAGE_OFFSET = 1482,
    EXAMINE_PARALYZED_MESSAGE_OFFSET = 1492,
    EXAMINE_CONFUSED_MESSAGE_OFFSET = 1504,
    EXAMINE_LEVITATED_MESSAGE_OFFSET = 1515,
    EXAMINE_ALERT_MESSAGE_OFFSET = 1527,
    EXAMINE_FLYING_MESSAGE_OFFSET = 1534,
    EXAMINE_AFTER_YOU_MESSAGE_OFFSET = 1549,
    EXAMINE_ATTACKING_MESSAGE_OFFSET = 1566,
    EXAMINE_WANDERING_MESSAGE_OFFSET = 1585,
    EXAMINE_TARGET_VISIBLE_MESSAGE_OFFSET = 1601,
    EXAMINE_TARGET_HIDDEN_MESSAGE_OFFSET = 1624,
    EXAMINE_CASTING_MESSAGE_OFFSET = 1649,
    EXAMINE_SLEEPY_MESSAGE_OFFSET = 1663,
    EXAMINE_HOLDING_MESSAGE_OFFSET = 1676,
    EXAMINE_RIGHT_HAND_MESSAGE_OFFSET = 1685,
    EXAMINE_LEFT_HAND_MESSAGE_OFFSET = 1704,
    EXAMINE_HUNGRY_MESSAGE_OFFSET = 1722,
    EXAMINE_ITEMS_KEY_MESSAGE_OFFSET = 1735,
    EXAMINE_ITEMS_PROMPT_OFFSET = 1764,
    EXAMINE_ONE_ITEM_FORMAT_OFFSET = 1787,
    EXAMINE_CLOUD_MESSAGE_OFFSET = 1799,
    EXAMINE_POOL_MESSAGE_OFFSET = 1815,
    EXAMINE_FLOOR_MESSAGE_OFFSET = 1830,
    EXAMINE_WALL_MESSAGE_OFFSET = 1848
};

/* 33-byte variant descriptor (catalog 7): only the flag word at +0x1f
   is read here (0x8000: a closed container ends its listing). */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern unsigned char video_class;
extern char far shared_message_buffer[];
#define examine_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define examine_hero shared_game_state.hero
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define special_actor_lists \
    (*(qmajik_actor far * far * far *) \
         (&floor_list_table + QMAJIK_FAR_POINTER_BYTES))
#define special_field_lists \
    (*(qmajik_item far * far * far *) \
         (&floor_list_table + 2 * QMAJIK_FAR_POINTER_BYTES))
#define definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern qmajik_menu_entry menu_list_entries[];
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define menu_list_entries \
    ((qmajik_menu_entry far *) \
         (&menu_display_data + QMAJIK_MENU_ENTRY_DATA_OFFSET))
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
#define examine_display \
    (*(qmajik_display_runtime far *) \
         ((unsigned char far *)&video_class - QMAJIK_DISPLAY_SETUP_PREFIX_BYTES))
#define message_buffer shared_message_buffer



/* The 'x' command: examine a picked square. Needs light, a clear line
   of sight and eyesight; a confused examiner just gazes at the pretty
   colors. A creature there (if not hidden, or the examiner sees the
   hidden) is described: tameness, conditions (stunned, paralyzed,
   confused, blind, levitated, or flying), what it hunts, what its hands
   hold, and whether its satiation has fallen below the hunger threshold.
   The square's visible items are then listed (a closed container's
   contents stay unlisted), and failing all else a cloud, pool,
   rubble-floor glyph, or wall glyph is reported. */
int examine_map_cell(qmajik_actor far *actor)
{
    int row;
    int column;
    int far *row_pointer;
    int far *column_pointer;
    int target_glyph;               /* assigned, never read - recovered as-is */
    qmajik_actor far *target;
    qmajik_pool_record far *hunger_status;
    qmajik_item far *floor_items_head;
    qmajik_item far *item_cursor;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int examination_value; /* hidden bit, item count, then glyph */
    register int found_condition;

    row_pointer = &row;
    column_pointer = &column;
    if (pick_map_target(actor, row_pointer, column_pointer) == 0)
        goto examination_failed;
    if (noticing_roll(*row_pointer, *column_pointer) <=
        QMAJIK_PERCENT_ROLL_FACES - effective_seeing(actor)) {
        write_message_line(cmd_examine_darkness);
        goto examination_failed;
    }
    if (can_see_coordinate(actor, *row_pointer,
                                *column_pointer) == 0) {
        write_message_line(cmd_examine_cannot_see);
        goto examination_failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
        write_message_line(cmd_examine_blind);
examination_failed:
        return 0;
    }
    if ((actor->state_flags & QMAJIK_CREATURE_CONFUSED) != 0) {
        write_message_line(cmd_examine_colors);
        actor->stored_moves += random_below(EXAMINE_CONFUSION_DELAY_ROLL);
        goto examination_succeeded;
    }

    ++actor->stored_moves;
    target = special_actor_lists[
        examine_map[*row_pointer][*column_pointer].creature];
    if (target != 0) {
        if ((examination_value =
                 target->state_flags & QMAJIK_CREATURE_HIDDEN) == 0 ||
            (examination_value &&
             (actor->state_flags & QMAJIK_CREATURE_SEES_HIDDEN) != 0)) {
        strcpy(message_buffer, cmd_examine_actor_prefix);
        if (target->leader != 0)
            strcat(message_buffer, cmd_examine_tame);
        strcat(message_buffer, describe_related_owner(target));
        write_message_line(message_buffer);
        target_glyph = target->glyph;

        if ((target->state_flags & QMAJIK_CREATURE_HUNTING) != 0) {
            found_condition = 0;
            strcpy(message_buffer, cmd_examine_looks);
            if (find_record_by_kind(target->effects,
                                    QMAJIK_EFFECT_STUNNED) != 0) {
                strcat(message_buffer, cmd_examine_stunned);
                found_condition = 1;
            }
            if ((target->modes & QMAJIK_CREATURE_CANNOT_SEE) != 0) {
                strcat(message_buffer, cmd_examine_blinded);
                found_condition = 1;
            }
            if (find_record_by_kind(target->effects,
                                    QMAJIK_EFFECT_PARALYZED) != 0) {
                strcat(message_buffer, cmd_examine_paralyzed);
                found_condition = 1;
            }
            if (find_record_by_kind(target->effects,
                                    QMAJIK_EFFECT_CONFUSION) != 0) {
                strcat(message_buffer, cmd_examine_confused);
                found_condition = 1;
            }
            if ((target->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
                strcat(message_buffer, cmd_examine_levitated);
                found_condition = 1;
            }
            if (found_condition == 0)
                strcat(message_buffer, cmd_examine_alert);
            if ((target->modes & QMAJIK_CREATURE_FLYING) != 0)
                strcat(message_buffer, cmd_examine_flying);
            write_message_line(message_buffer);

            if (target->quarry == examine_hero) {
                write_message_line(cmd_examine_after_you);
            } else if (target->quarry != 0) {
                strcpy(message_buffer, cmd_examine_attacking);
                strcat(message_buffer, describe_related_owner(target->quarry));
                write_message_line(message_buffer);
                blink_visible_target(target);
            } else if (target != examine_hero) {
                write_message_line(cmd_examine_wandering);
            }
            if (target->quarry != 0) {
                if (find_visible_actor(target->row, target->column,
                                       target->quarry->row,
                                       target->quarry->column) != 0)
                    write_message_line(cmd_examine_target_visible);
                else
                    write_message_line(cmd_examine_target_hidden);
            }
        } else if ((target->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
            write_message_line(cmd_examine_casting);
        } else {
            write_message_line(cmd_examine_sleepy);
        }

        if (target->equipment_slots != 0) {
            if (target->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != 0) {
                strcpy(message_buffer, cmd_examine_holding);
                strcat(message_buffer,
                            format_item_display_name(
                                target->equipment_slots[
                                    QMAJIK_RIGHT_HAND_SLOT]));
                strcat(message_buffer, cmd_examine_right_hand);
                write_message_line(message_buffer);
            }
            if (target->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != 0 &&
                target->equipment_slots[QMAJIK_LEFT_HAND_SLOT] !=
                    target->equipment_slots[QMAJIK_RIGHT_HAND_SLOT]) {
                strcpy(message_buffer, cmd_examine_holding);
                strcat(message_buffer,
                            format_item_display_name(
                                target->equipment_slots[
                                    QMAJIK_LEFT_HAND_SLOT]));
                strcat(message_buffer, cmd_examine_left_hand);
                write_message_line(message_buffer);
            }
        }
        if ((hunger_status = find_record_by_kind(
                 target->effects, QMAJIK_EFFECT_HUNGER)) != 0 &&
            hunger_status->magnitude < EXAMINE_HUNGER_THRESHOLD)
            write_message_line(cmd_examine_hungry);
        }
    }

    floor_items_head = special_object_lists[
        examine_map[*row_pointer][*column_pointer].floor_list];
    clear_screen_entries();
    examination_value = 0;
    item_cursor = floor_items_head;
    goto continue_item_scan;

scan_visible_item:
    definition = &definition_groups[item_cursor->item_class][item_cursor->kind];
    descriptor = &definition->variants[item_cursor->variant];
    if (find_record_by_kind(item_cursor->effects,
                            QMAJIK_EFFECT_CONCEALED_ITEM) != 0) {
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0) {
            while (item_cursor != 0) {
                if (item_cursor->next != 0 &&
                    (item_cursor->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                    break;
                while (item_cursor != 0 &&
                       (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                    item_cursor = item_cursor->next;
                if (item_cursor != 0)
                    item_cursor = item_cursor->next;
            }
        }
        while (item_cursor != 0 &&
               (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
            item_cursor = item_cursor->next;
    } else {
        add_text_list_entry(item_cursor, 0);
        ++examination_value;
        definition = &definition_groups[item_cursor->item_class]
                                       [item_cursor->kind];
        descriptor = &definition->variants[item_cursor->variant];
        if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0 &&
            find_record_by_kind(item_cursor->effects,
                                QMAJIK_EFFECT_CLOSED_CONTAINER) != 0) {
            while (item_cursor != 0) {
                if (item_cursor->next != 0 &&
                    (item_cursor->next->flags & QMAJIK_ITEM_IN_PILE) == 0)
                    break;
                while (item_cursor != 0 &&
                       (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                    item_cursor = item_cursor->next;
                if (item_cursor != 0)
                    item_cursor = item_cursor->next;
            }
        }
        while (item_cursor != 0 &&
               (item_cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
            item_cursor = item_cursor->next;
    }
    if (item_cursor != 0)
        item_cursor = item_cursor->next;

continue_item_scan:
    if (item_cursor != 0)
        goto scan_visible_item;

    if (target != 0 && menu_list_count != 0 &&
        examine_display.video_class == EXAMINE_CGA_COLOUR_VIDEO_CLASS) {
        write_message_line(cmd_examine_items_key);
        read_and_echo_key();
    }
    if (menu_list_count > EXAMINE_SINGLE_ITEM_COUNT) {
        floor_items_head = select_menu_list_record(
            cmd_examine_items_prompt, EXAMINE_MENU_PROMPT_SILENT);
        goto examination_succeeded;
    }
    if (menu_list_count == EXAMINE_SINGLE_ITEM_COUNT) {
        sprintf(message_buffer, cmd_examine_one_item,
                       format_item_display_name(
                           menu_list_entries[0].target.record));
        write_message_line(message_buffer);
        goto examination_succeeded;
    }
    if (find_record_by_kind(
            special_field_lists[
                examine_map[*row_pointer][*column_pointer].record_list],
            QMAJIK_EFFECT_CLOUD) != 0) {
        write_message_line(cmd_examine_cloud);
        goto examination_succeeded;
    }
    if (find_record_by_kind(
            special_field_lists[
                examine_map[*row_pointer][*column_pointer].record_list],
            QMAJIK_EFFECT_MAP_FIELD) != 0) {
        write_message_line(cmd_examine_pool);
        goto examination_succeeded;
    }
    examination_value = map_cell_glyph(*row_pointer, *column_pointer);
    if ((examination_value &= QMAJIK_LOW_BYTE_MASK) == QMAJIK_RUBBLE_GLYPH ||
        examination_value == EXAMINE_FLOOR_GLYPH_FIRST ||
        examination_value == EXAMINE_FLOOR_GLYPH_SECOND ||
        examination_value == EXAMINE_FLOOR_GLYPH_THIRD ||
        examination_value == EXAMINE_FLOOR_GLYPH_FOURTH)
        write_message_line(cmd_examine_floor);
    else if (examination_value == QMAJIK_WALL_GLYPH)
        write_message_line(cmd_examine_wall);

examination_succeeded:
    return 1;
}

#undef menu_list_entries
#undef examine_display
#undef menu_list_count
#undef message_buffer
#undef definition_groups
#undef special_field_lists
#undef special_actor_lists
#undef special_object_lists
#undef examine_hero
#undef examine_map
/* ===== End inlined source: examine.c ===== */
#undef special_actor_lists
#undef special_object_lists
#undef special_shared
/* ===== Begin inlined source: disarm.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
#include "menus.h"
/* Adjacent-trap disarming command. Recovered from MAJIK.EXE. */
/* Uppercase-D trap-disarming action recovered from MAJIK.EXE. */

enum disarm_message_offset {
    DISARM_FLYING_MESSAGE_OFFSET = 1880,
    DISARM_CONFUSED_MESSAGE_OFFSET = 1913,
    DISARM_NOTHING_AVAILABLE_MESSAGE_OFFSET = 1937,
    DISARM_PROMPT_OFFSET = 1955,
    DISARM_NOTHING_CHOSEN_MESSAGE_OFFSET = 1973,
    DISARM_ATTEMPT_MESSAGE_OFFSET = 1988,
    DISARM_SUCCESS_MESSAGE_OFFSET = 2014
};

extern unsigned char movement_and_startup_data;
extern unsigned char floor_list_table;
#define disarm_column_delta ((int far *)(&movement_and_startup_data - 20))
#define disarm_row_delta ((int far *)(&movement_and_startup_data))
#define disarm_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define disarm_hero shared_game_state.hero
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
extern char far *action_blocked_message;
extern unsigned char far menu_display_data;
#define action_blocked_message QMAJIK_MENU_ACTION_BLOCKED_FAR(menu_display_data)



/* The 'D' command: disarm a visible trap on an adjacent square (an
   item carrying a kind-0x56 record and no hidden 0x55 marker). Twice
   the dexterity total (tag 0x41e) must beat d100: success removes the
   trap's grouped records; failure springs its 0x45e handlers, then its
   0x45f handlers if the actor still stands. Costs a double move unless
   the trap killed the actor. */
int disarm_trap(qmajik_actor far *actor)
{
    int target_column;
    qmajik_item far *selected;
    qmajik_item far *item;
    qmajik_pool_record far *record;
    register int direction;         /* the direction, then the candidate count */
    register int target_row;

    if (disarm_hero == actor &&
        (actor->modes & QMAJIK_CREATURE_ACTION_BLOCKED) != 0) {
        write_message_line(action_blocked_message);
    } else if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_disarm_flying);
    } else if (find_record_by_kind(actor->effects,
                                   QMAJIK_EFFECT_CONFUSION) != 0) {
        write_message_line(cmd_disarm_confused);
    } else {
        direction = choose_actor_direction(actor);
        if (direction != 0) {
            target_row = actor->row +
                         disarm_row_delta[direction];
            target_column = actor->column +
                            disarm_column_delta[direction];
            direction = 0;
            item = special_object_lists[
                disarm_map[target_row][target_column].floor_list];
            clear_screen_entries();
            while (item != 0) {
                if ((record = find_record_by_kind(
                         item->effects, QMAJIK_EFFECT_HAZARD)) != 0) {
                    if ((record = find_record_by_kind(
                             item->effects,
                             QMAJIK_EFFECT_CONCEALED_ITEM)) == 0) {
                        ++direction;
                        add_text_list_entry(item, 0);
                    }
                }
                item = item->next;
            }
            if (direction == 0) {
                write_message_line(cmd_disarm_nothing_available);
            } else {
                selected = select_menu_list_record(cmd_disarm_prompt, 0);
                if (selected == 0) {
                    write_message_line(cmd_disarm_nothing_chosen);
                    goto failed;
                }
                goto selected_trap;
            }
        }
    }
failed:
    return 0;

selected_trap:
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    write_message_line(cmd_disarm_attempt);
    if (random_below(100) <
        total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                           actor->stats->base_stats[
                               QMAJIK_AGILITY_BASE_STAT_INDEX]) * 2) {
        play_sound_effect(QMAJIK_SOUND_PULSES_RANDOM);
        write_message_line(cmd_disarm_success);
        record = find_record_by_kind(selected->effects,
                                     QMAJIK_EFFECT_HAZARD);
        while (record->previous != 0 &&
               (record->previous->flags & 1) != 0)
            record = record->previous;
        detach_and_free_object_run(selected, record);
    } else {
        any_effect_handles(selected->effects, QMAJIK_TAG_MAP_FIELD, actor);
        if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0)
            any_effect_handles(selected->effects, QMAJIK_TAG_POST_TRIGGER, actor);
    }
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0)
        actor->stored_moves += pace_after_effects(actor) * 2;
    return 1;
}

#undef action_blocked_message
#undef special_object_lists
#undef disarm_hero
#undef disarm_map
#undef disarm_row_delta
#undef disarm_column_delta
/* ===== End inlined source: disarm.c ===== */
#undef special_object_lists
#undef special_shared
/* ===== Begin inlined source: jumpcmd.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "actors.h"
/* Actor jump command. Recovered from MAJIK.EXE. */

enum jump_command_data_layout {
    JUMP_FLYING_MESSAGE_OFFSET = 2029,
    JUMP_LEVITATED_MESSAGE_OFFSET = 2059,
    JUMP_WHOOSH_MESSAGE_OFFSET = 2087,
    JUMP_TIRED_MESSAGE_OFFSET = 2097,
    JUMP_HEAVY_MESSAGE_OFFSET = 2124,
    JUMP_SHORT_MESSAGE_OFFSET = 2143,
    JUMP_FAR_MESSAGE_OFFSET = 2167
};

enum jump_command_rule {
    JUMP_CANCELLED_DIRECTION = 0,
    JUMP_RANDOM_DIRECTION_ROLL = 9,
    JUMP_SOUND_ROLL = 20,
    JUMP_SOUND_LIMIT = 11,
    JUMP_TIRING_ROLL = 20,
    JUMP_TIRING_LIMIT = 3,
    JUMP_STRENGTH_DIVISOR = 3,
    JUMP_FUMBLE_ROLL = 100,
    JUMP_DEXTERITY_SCALE = 2,
    JUMP_MINOR_FUMBLE_LIMIT = 51,
    JUMP_MAJOR_FUMBLE_PENALTY = 2,
    JUMP_LIGHT_BURDEN_LIMIT = 20,
    JUMP_MEDIUM_BURDEN_LIMIT = 50,
    JUMP_HEAVY_BURDEN_LIMIT = 100,
    JUMP_VERY_HEAVY_BURDEN_LIMIT = 175,
    JUMP_MAXIMUM_BURDEN = 250,
    JUMP_DISPLACEMENT_SCALE = 20,
    JUMP_HEAVY_DISPLACEMENT_PENALTY = 20,
    JUMP_VERY_HEAVY_DISPLACEMENT_PENALTY = 40,
    JUMP_EXTREME_DISPLACEMENT_PENALTY = 60,
    JUMP_MAP_DISTANCE_DIVISOR = 40,
    JUMP_DESTINATION_ROW_SHIFT = 8
};


typedef int jump_power;
typedef int actor_burden;



/* The 'j' command: jump. A confused actor jumps in a random noncentral
   direction. Power is a third of the strength total, docked one or two
   when a doubled dexterity check fails;
   carried weight then bands the distance (power*20 plus 20 down to
   minus 60, in fifths of a square) and may ground the jump entirely.
   A 3-in-20 roll first strains the jumper with a one-point strength
   drain. The flight itself is a movement record grouped with a packed
   row-and-column destination record, walked by move_actor_along_line. */
int jump_actor(qmajik_actor far *actor)
{
    int far *row_pointer;
    int far *column_pointer;
    int destination_row;
    int destination_column;
    qmajik_pool_record far *record;
    qmajik_pool_record far *secondary;
    int direction;
    actor_burden burden;
    register int displacement;
    register jump_power power;

    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_jump_flying_message);
    } else if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
        write_message_line(cmd_jump_levitated_message);
    } else {
        if (find_record_by_kind(actor->effects,
                                QMAJIK_EFFECT_CONFUSION) != 0) {
            do {
                direction = random_below(JUMP_RANDOM_DIRECTION_ROLL);
            } while (direction == QMAJIK_DIRECTION_CENTER);
        } else {
            direction = choose_actor_direction(actor);
        }

        if (direction != JUMP_CANCELLED_DIRECTION) {
            play_sound_effect(QMAJIK_SOUND_ALTERNATING_RISE);
            if (random_below(JUMP_SOUND_ROLL) < JUMP_SOUND_LIMIT)
                write_message_line(cmd_jump_whoosh_message);
            if (random_below(JUMP_TIRING_ROLL) < JUMP_TIRING_LIMIT) {
                prepend_effect_record(actor, QMAJIK_EFFECT_TIRED, 0, -1,
                                      QMAJIK_TAG_STRENGTH, 0);
                write_message_line(cmd_jump_tired_message);
            }

            power = total_actor_effect(
                             actor, QMAJIK_TAG_STRENGTH,
                             actor->stats->base_stats[
                                 QMAJIK_STRENGTH_BASE_STAT_INDEX]) /
                    JUMP_STRENGTH_DIVISOR;
            if (random_below(JUMP_FUMBLE_ROLL) >
                total_actor_effect(actor, QMAJIK_TAG_DEXTERITY,
                                   actor->stats->base_stats[
                                       QMAJIK_AGILITY_BASE_STAT_INDEX]) *
                    JUMP_DEXTERITY_SCALE) {
                if (random_below(JUMP_FUMBLE_ROLL) <
                    JUMP_MINOR_FUMBLE_LIMIT)
                    --power;
                else
                    power -= JUMP_MAJOR_FUMBLE_PENALTY;
            }

            burden = actor_weight(actor);
            if (burden < JUMP_LIGHT_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE +
                               JUMP_DISPLACEMENT_SCALE;
            else if (burden < JUMP_MEDIUM_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE;
            else if (burden < JUMP_HEAVY_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE -
                               JUMP_HEAVY_DISPLACEMENT_PENALTY;
            else if (burden < JUMP_VERY_HEAVY_BURDEN_LIMIT)
                displacement = power * JUMP_DISPLACEMENT_SCALE -
                               JUMP_VERY_HEAVY_DISPLACEMENT_PENALTY;
            else if (burden < JUMP_MAXIMUM_BURDEN)
                displacement = power * JUMP_DISPLACEMENT_SCALE -
                               JUMP_EXTREME_DISPLACEMENT_PENALTY;
            else
                displacement = 0;

            if (displacement > 0)
                goto jump_ready;
            write_message_line(cmd_jump_heavy_message);
        }
    }
jump_cancelled:
    return 0;

jump_ready:
    record = prepend_effect_record(actor, QMAJIK_EFFECT_ITEM_FLIGHT, 0,
                                   displacement, 0, 0);
    record->flags |= QMAJIK_JUMP_MOVEMENT_RECORD_ACTIVE;
    row_pointer = &destination_row;
    column_pointer = &destination_column;
    offset_position(actor->row, actor->column,
                    row_pointer, column_pointer,
                    displacement / JUMP_MAP_DISTANCE_DIVISOR, direction);
    secondary = make_record(
        QMAJIK_EFFECT_FLIGHT_TARGET, 0,
        (destination_row << JUMP_DESTINATION_ROW_SHIFT) |
            destination_column,
        0, 0);
    insert_node_after(record, secondary);

    destination_row = actor->row;
    destination_column = actor->column;
    move_actor_along_line(actor, record);
    refresh_actor_view_edges(actor);
    if (actor->row == destination_row &&
        actor->column == destination_column)
        write_message_line(cmd_jump_short_message);
    else
        write_message_line(cmd_jump_far_message);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
/* ===== End inlined source: jumpcmd.c ===== */

/* ===== End inlined source: dircmds.c ===== */
/* ===== Begin inlined source: pickup.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "items.h"
#include "gstate.h"
/* Floor-item pickup command. Recovered from MAJIK.EXE. */
/* P pick-up action recovered from MAJIK.EXE. */

enum pickup_message_offset {
    PICKUP_ARTICLE_OFFSET = 617,
    PICKUP_NO_HANDS_MESSAGE_OFFSET = 2191,
    PICKUP_FLYING_MESSAGE_OFFSET = 2220,
    PICKUP_LEVITATED_MESSAGE_OFFSET = 2257,
    PICKUP_GROPE_MESSAGE_OFFSET = 2296,
    PICKUP_NOTHING_HERE_MESSAGE_OFFSET = 2326,
    PICKUP_PROMPT_OFFSET = 2351,
    PICKUP_NOTHING_MESSAGE_OFFSET = 2365,
    PICKUP_TOO_BIG_MESSAGE_OFFSET = 2380,
    PICKUP_OUT_OF_CONTAINER_MESSAGE_OFFSET = 2394,
    PICKUP_TWO_HANDS_SUFFIX_OFFSET = 2423,
    PICKUP_PACK_PREFIX_OFFSET = 2443,
    PICKUP_PACK_SUFFIX_OFFSET = 2455,
    PICKUP_PREFIX_OFFSET = 2469
};

enum pickup_rule {
    PICKUP_HIDDEN_SEARCH_ROLL_FACES = 20,
    PICKUP_HIDDEN_SEARCH_FAILURE_LIMIT = 16,
    PICKUP_MAXIMUM_PORTABLE_BULK = 50
};

#define PICKUP_ITEM_BULK(item) ((item)->appearance)

/* 33-byte variant descriptor (catalog 7): the category word at +0x1d
   (0x800: needs both hands) and the flag word at +0x1f (0x8000: a
   closed container ends its listing) are read here. */
/* Eleven-byte kind entry from a class table (catalog 7). */
extern unsigned char floor_list_table;
extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define pickup_map \
    (*(qmajik_index_row far * far *) \
        (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
#define special_object_lists \
    (*(qmajik_item far * far * far *)&floor_list_table)
#define definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
extern int object_selection_state;
#define message_buffer shared_message_buffer
extern unsigned char far menu_display_data;
#define object_selection_state (*(int far *)(&menu_display_data + 24))



/* The 'p' command: pick something up off the actor's own square.
   Wants hands, ground contact, and a 4-in-20 fumble roll when the
   square cannot be seen. Hidden items (kind 0x55) and the contents of
   closed containers stay unlisted; bulk 50 or more will not lift. The
   item's 0x3fd handlers run, it leaves its square, and it lands in a
   free hand (a both-hands item -- category 0x800 -- wants both free)
   or otherwise in the pack. Arrival runs the 0x3f0 handlers, plus
   0x3ec when it settled in a hand. Costs one move. */
int pick_up_item(qmajik_actor far *actor)
{
    int row;
    int column;
    qmajik_item far *selected;
    qmajik_item far *cursor;
    qmajik_item far * far *hands;
    qmajik_item_variant far *descriptor_base;
    qmajik_item_variant far *descriptor;
    qmajik_item_kind far *definition;
    register int put_in_inventory;
    register int count;

    if (actor->equipment_slots == 0) {
        write_message_line(cmd_pickup_no_hands);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_FLYING) != 0) {
        write_message_line(cmd_pickup_flying);
        goto failed;
    }
    if ((actor->modes & QMAJIK_CREATURE_LEVITATED) != 0) {
        write_message_line(cmd_pickup_levitated);
        goto failed;
    }
    if (can_see_coordinate(actor, actor->row, actor->column) == 0 &&
        random_below(PICKUP_HIDDEN_SEARCH_ROLL_FACES) <
            PICKUP_HIDDEN_SEARCH_FAILURE_LIMIT) {
        write_message_line(cmd_pickup_grope);
        goto succeeded;
    }

    clear_screen_entries();
    row = actor->row;
    column = actor->column;
    selected = special_object_lists[
        pickup_map[row][column].floor_list];
    if (selected == 0) {
        write_message_line(cmd_pickup_nothing_here);
        goto failed;
    }
    if (selected->next != 0 ||
        find_record_by_kind(selected->effects,
                            QMAJIK_EFFECT_CONCEALED_ITEM) != 0) {
        count = 0;
        cursor = selected;
        goto scan_condition;

scan_body:
        if (find_record_by_kind(cursor->effects,
                                QMAJIK_EFFECT_CONCEALED_ITEM) != 0) {
            while ((cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                cursor = cursor->next;
        } else {
            add_text_list_entry(cursor, 0);
            selected = cursor;
            ++count;
            definition = &definition_groups[cursor->item_class][cursor->kind];
            descriptor = &definition->variants[cursor->variant];
            if ((descriptor->flags & QMAJIK_DESCRIPTOR_EFFECTS_STOP) != 0 &&
                find_record_by_kind(cursor->effects,
                                    QMAJIK_EFFECT_CLOSED_CONTAINER) != 0) {
                cursor = cursor->next;
                while (cursor != 0) {
                    if ((cursor->flags & QMAJIK_ITEM_IN_PILE) == 0)
                        break;
                    while ((cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                        cursor = cursor->next;
                    if (cursor != 0)
                        cursor = cursor->next;
                }
            }
            while ((cursor->flags & QMAJIK_ITEM_CHAINED) != 0)
                cursor = cursor->next;
        }
        if (cursor != 0)
            cursor = cursor->next;

scan_condition:
        if (cursor != 0)
            goto scan_body;

        if (count != 1) {
            selected = select_menu_list_record(cmd_pickup_prompt, 1);
            if (selected == 0) {
                write_message_line(cmd_pickup_nothing);
                goto failed;
            }
        }
    }

    if (PICKUP_ITEM_BULK(selected) >= PICKUP_MAXIMUM_PORTABLE_BULK) {
        write_message_line(cmd_pickup_too_big);
failed:
        return 0;
    }

    any_effect_handles(selected->effects, QMAJIK_TAG_BEFORE_PICK_UP,
                       selected);
    play_sound_effect(QMAJIK_SOUND_BURST_DESCENDING);
    detach_object_chain(selected);
    put_in_inventory = 0;
    message_buffer[0] = 0;
    if ((selected->flags & QMAJIK_ITEM_IN_PILE) != 0) {
        write_message_line(cmd_pickup_out_of_container);
        selected->flags &= QMAJIK_CLEAR_WORD_BIT_4_MASK;
    }

    if (object_selection_state != 0)
        goto use_inventory;

    hands = actor->equipment_slots;
    descriptor_base =
        definition_groups[selected->item_class][selected->kind].variants;
    descriptor_base = &descriptor_base[selected->variant];
    if ((descriptor_base->categories & QMAJIK_CATEGORY_TWO_HANDED) != 0) {
        if (hands[QMAJIK_RIGHT_HAND_SLOT] == 0 &&
            hands[QMAJIK_LEFT_HAND_SLOT] == 0) {
            hands[QMAJIK_LEFT_HAND_SLOT] = selected;
            goto put_in_right_hand;
        }
        put_in_inventory = 1;
        strcpy(message_buffer, cmd_pickup_article);
        strcat(message_buffer,
                    format_item_display_name(selected));
        strcat(message_buffer, cmd_pickup_two_hands);
        write_message_line(message_buffer);
        goto hands_done;
    }
    if (hands[QMAJIK_RIGHT_HAND_SLOT] == 0)
        goto put_in_right_hand;
    if (hands[QMAJIK_LEFT_HAND_SLOT] == 0)
        goto put_in_left_hand;
use_inventory:
    put_in_inventory = 1;
    goto hands_done;
put_in_left_hand:
    hands[QMAJIK_LEFT_HAND_SLOT] = selected;
    goto hands_done;
put_in_right_hand:
    hands[QMAJIK_RIGHT_HAND_SLOT] = selected;
hands_done:

    if (put_in_inventory != 0) {
        selected->row = actor->row;
        selected->column = actor->column;
        run_tag_items(selected, QMAJIK_TAG_ENTITY_ARRIVAL);
        if (insert_inventory_chain(actor, selected) != 0)
            goto succeeded;
        strcpy(message_buffer, cmd_pickup_pack_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        strcat(message_buffer, cmd_pickup_pack_suffix);
        write_message_line(message_buffer);
    } else {
        selected->row = actor->row;
        selected->column = actor->column;
        strcpy(message_buffer, cmd_pickup_prefix);
        strcat(message_buffer, format_item_display_name(selected));
        write_message_line(message_buffer);
        run_tag_items(selected, QMAJIK_TAG_ENTITY_ARRIVAL);
        walk_mutating_effects(selected, QMAJIK_TAG_ON_PICK_UP);
    }

succeeded:
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}

#undef message_buffer
#undef definition_groups
#undef special_object_lists
#undef pickup_map
#undef PICKUP_ITEM_BULK

#undef object_selection_state
/* ===== End inlined source: pickup.c ===== */
/* ===== Begin inlined source: throwitm.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "gstate.h"
/* Monster item-throwing at its quarry, recovered from MAJIK.EXE. */

enum throw_item_message_offset {
    THROW_ITEM_MISSING_MESSAGE_OFFSET = 2483,
    THROW_ITEM_FORMAT_OFFSET = 2487
};

enum actor_throw_rule {
    ACTOR_THROW_MAXIMUM_DISTANCE = 10,
    ACTOR_THROW_SINGLE_ITEM = 1,
    ACTOR_THROW_PACE_DIVISOR = 2,
    ACTOR_THROW_PACE_BASE = 1,
    ACTOR_THROW_KIND_VARIANTS_OFFSET = 7206
};

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
/* +0x143: the hero far pointer (0x4_06B3). */
#define throwing_hero \
    shared_game_state.hero
#define thrown_definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
/* The throwable kind's variant table (item_definition_data+7206): an item may be
   thrown when its kind entry carries this variants pointer. */
#define throwable_kind_variants \
    (*(char far *) \
         (&item_definition_data + ACTOR_THROW_KIND_VARIANTS_OFFSET))
#define throwing_message_buffer shared_message_buffer



/* A monster's throw at its quarry, taken when the quarry is within
   ten rows and columns. The first throwable item (its kind entry
   carries the throwable variants pointer) is taken from the right
   hand, the left hand, then the pack; a held item's tag-0x3eb
   handlers may refuse to let go, wasting the turn. A stack clones one
   off and decrements its quantity record (kind 10). The throw is
   announced when the hero can see the thrower, and start_item_flight
   sends the item at the quarry's square. Costs half a move plus one. */
int throw_actor_item(qmajik_actor far *actor)
{
    qmajik_pool_record far *record;
    qmajik_item far *item;
    qmajik_item far *projectile;
    char far *name;

    if (__abs__((int)actor->row - actor->quarry->row) >
            ACTOR_THROW_MAXIMUM_DISTANCE ||
        __abs__((int)actor->column - actor->quarry->column) >
            ACTOR_THROW_MAXIMUM_DISTANCE)
        return 0;

    if (actor->equipment_slots == 0) {
        write_message_line(cmd_missing_throw_item_message);
        write_message_line(describe_related_owner(actor));
        return 0;
    }

    item = actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT];
    if (item == 0)
        return 0;
    if (thrown_definition_groups[item->item_class][item->kind].variants !=
        &throwable_kind_variants) {
        item = actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT];
        if (item == 0)
            return 0;
        if (thrown_definition_groups[item->item_class][item->kind].variants !=
            &throwable_kind_variants) {
            item = actor->inventory;
            while (item != 0) {
                if (thrown_definition_groups[item->item_class][item->kind]
                        .variants == &throwable_kind_variants)
                    break;
                item = item->next;
            }
        }
    }
    if (item == 0)
        return 0;

    if ((actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item &&
         run_tag_items(
             actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT],
             QMAJIK_TAG_FASTENED_ITEM) != 0) ||
        (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item &&
         actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
         run_tag_items(
             actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT],
             QMAJIK_TAG_FASTENED_ITEM) != 0)) {
        actor->stored_moves += pace_after_effects(actor);
        return 1;
    }

    record = find_record_by_kind(item->effects, QMAJIK_EFFECT_QUANTITY);
    if (record == 0 || record->magnitude == ACTOR_THROW_SINGLE_ITEM) {
        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] != item &&
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] != item)
            unlink_actor_node(actor, item);

        if (actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] == item) {
            actor->equipment_slots[QMAJIK_RIGHT_HAND_SLOT] = 0;
            if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
                actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;
        }
        if (actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] == item)
            actor->equipment_slots[QMAJIK_LEFT_HAND_SLOT] = 0;

        item->row = actor->row;
        item->column = actor->column;
        projectile = item;
    } else {
        --record->magnitude;
        projectile = clone_object_record(item);
        projectile->row = actor->row;
        projectile->column = actor->column;
        record = find_record_by_kind(
            projectile->effects, QMAJIK_EFFECT_QUANTITY);
        if (projectile->effects == record)
            projectile->effects = record->next;
        unlink_node(record);
        free_record_chain(record);
    }

    if (can_see_coordinate(throwing_hero,
                                  actor->row, actor->column) != 0) {
        sprintf(throwing_message_buffer,
                                cmd_throwing_message_format,
                                describe_related_owner(actor));
        name = format_item_display_name(projectile);
        strcat(throwing_message_buffer, name);
        write_message_line(throwing_message_buffer);
    }

    start_item_flight(actor, projectile, actor->quarry->row,
                      actor->quarry->column);
    actor->stored_moves +=
        pace_after_effects(actor) / ACTOR_THROW_PACE_DIVISOR +
        ACTOR_THROW_PACE_BASE;
    return 1;
}

#undef throwing_message_buffer
#undef throwable_kind_variants
#undef thrown_definition_groups
#undef throwing_hero
/* ===== End inlined source: throwitm.c ===== */
/* ===== Begin inlined source: itemhit.c ===== */
#include "qapi.h"
#include "cmddata.h"
#include "items.h"
#include "gstate.h"
/* Thrown-item impact, damage, messaging, and breakage handling,
   recovered from MAJIK.EXE. */

enum item_impact_message_offset {
    OTHER_ACTOR_IMPACT_FORMAT_OFFSET = 2503,
    PLAYER_IMPACT_FORMAT_OFFSET = 2519,
    SHATTERED_IMPACT_MESSAGE_OFFSET = 2534,
    INTERRUPTED_IMPACT_MESSAGE_OFFSET = 2549,
    WAKING_IMPACT_FORMAT_OFFSET = 2574,
    WAKING_IMPACT_SUFFIX_OFFSET = 2581
};

/* 33-byte variant descriptor (catalog 7) with the throw-damage dice
   at +0x0a and the flag word at +0x1f (0x100: roll the dice). */
/* Eleven-byte kind entry from a class table (catalog 7). */

extern unsigned char item_definition_data;
extern char far shared_message_buffer[];
#define impact_definition_groups \
    ((qmajik_item_kind far * far *) \
         (&item_definition_data + QMAJIK_ITEM_CLASS_POINTER_TABLE_OFFSET))
#define impact_message_buffer shared_message_buffer



/* Land a flying item on the actor's square. The victim rounds on the
   thrower (and stops never-noticing); a visible hit is announced. The
   item settles on the map and, unless flag-word 0x80 protects it, may
   shatter (11-in-20 with a 0x41c handler present) instead of hurting.
   Damage is the descriptor's dice under flag 0x100, else size/7+1,
   then runs the shield, the 0x40a armour percentage and the material
   reaction before landing on hit points. A hit interrupts the hero's
   casting, wakes a sleeper, can kill, and a small (size under 20)
   item breaks 3-in-10. */
int resolve_item_impact(qmajik_actor far *actor,
                        qmajik_item far *item)
{
    qmajik_item_variant far *definition;
    qmajik_item_variant far *variants;
    qmajik_pool_record far *record;
    register int amount;
    register int armour;     /* percent of the damage soaked */

    if ((shared_game_state.hero != actor &&
         (shared_game_state.focus_actor == shared_game_state.hero ||
          shared_game_state.focus_actor->leader != 0)) ||
        (shared_game_state.focus_actor->leader != 0 && actor->leader == 0)) {
        actor->quarry = shared_game_state.focus_actor;
        actor->modes &= QMAJIK_CREATURE_CAN_NOTICE_MASK;
    }

    play_sound_effect(QMAJIK_SOUND_CRASH_REPEATED);
    if (find_visible_actor(shared_game_state.hero->row,
                                shared_game_state.hero->column,
                                actor->row, actor->column) != 0) {
        if (shared_game_state.hero != actor) {
            sprintf(impact_message_buffer,
                                  cmd_other_actor_impact_format,
                                  format_item_display_name(item));
            strcat(impact_message_buffer,
                                  describe_related_owner(actor));
        } else {
            sprintf(impact_message_buffer,
                                  cmd_player_impact_format,
                                  format_item_display_name(item));
        }
        write_message_line(impact_message_buffer);
    }

    place_on_map(actor->row, actor->column, item);
    if ((actor->state_flags & QMAJIK_CREATURE_GONE) != 0)
        return 1;

    if ((record = find_record_by_kind(
             actor->effects, QMAJIK_EFFECT_REMOVED_ON_HIT)) != 0)
        detach_and_free_effect(actor, record);

    amount = 0;
    variants = impact_definition_groups[item->item_class][item->kind].variants;
    definition = &variants[item->variant];
    if ((definition->flags & QMAJIK_DESCRIPTOR_HAS_DAMAGE_DICE) != 0) {
        amount += roll_dice_total(definition->secondary_dice_base,
                                    definition->secondary_dice_count,
                                    definition->secondary_dice_faces);
    } else {
        amount = item->appearance / QMAJIK_IMPACT_SIZE_DIVISOR +
            QMAJIK_IMPACT_BASE_DAMAGE;
    }

    any_effect_handles(item->effects, QMAJIK_TAG_ITEM_IMPACT, actor);
    if (item->flags != QMAJIK_ITEM_IMPACT_PROTECTED &&
        random_below(QMAJIK_IMPACT_SHATTER_ROLL_FACES) <
            QMAJIK_IMPACT_SHATTER_ROLL_UNDER &&
        find_record_by_tag(item->effects, QMAJIK_TAG_ITEM_SHATTER) != 0) {
        if (can_see_coordinate(shared_game_state.hero,
                                       actor->row, actor->column) != 0)
            write_message_line(cmd_shattered_impact_message);
        play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
        any_effect_handles(item->effects, QMAJIK_TAG_ITEM_SHATTER, item);
        goto damage_item;
    }

    amount = intercept_damage_with_shield(actor, amount);
    armour = total_actor_effect(actor, QMAJIK_EFFECT_ARMOUR,
                                   actor->stats->armour_base);
    amount = amount - (amount * armour) / QMAJIK_PERCENT_ROLL_FACES;
    amount = apply_material_reaction(actor, item, amount);
    actor->stats->hit_points -= amount;

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 &&
        (actor->state_flags & QMAJIK_CREATURE_HUNTING) == 0) {
        if (shared_game_state.hero == actor) {
            if ((actor->state_flags & QMAJIK_CREATURE_CASTING) != 0) {
                write_message_line(cmd_interrupted_impact_message);
                set_record_state(actor, QMAJIK_STATE_START_HUNTING);
            }
        } else if ((actor->state_flags & QMAJIK_CREATURE_ASLEEP) != 0) {
            sprintf(impact_message_buffer,
                                  cmd_waking_impact_format,
                                  describe_related_owner(actor));
            strcat(impact_message_buffer,
                                  cmd_waking_impact_suffix);
            write_message_line(impact_message_buffer);
            set_record_state(actor, QMAJIK_STATE_START_HUNTING);
        }
    }

    if ((actor->state_flags & QMAJIK_CREATURE_GONE) == 0 && actor->stats->hit_points < 0)
        destroy_actor(actor);

    if (random_below(QMAJIK_IMPACT_WEAR_ROLL_FACES) <
            QMAJIK_IMPACT_WEAR_ROLL_UNDER &&
        item->appearance < QMAJIK_IMPACT_FRAGILE_SIZE_LIMIT &&
        item->flags != QMAJIK_ITEM_IMPACT_PROTECTED) {
damage_item:
        remove_actor_record(item, 1L);
    }
    return 1;
}

#undef impact_message_buffer
#undef impact_definition_groups
/* ===== End inlined source: itemhit.c ===== */

#define QMAJIK_SEGMENT QMAJIK_SEGMENT_COMMAND_SYSTEM
/* ===== Begin inlined source: actutil.c ===== */
#include "qapi.h"
#include "gstate.h"
#if !defined(QMAJIK_SEGMENT) || \
    QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS
#include "statdata.h"
#endif
/* Small action and selection routines recovered from MAJIK.EXE. */


#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_COMMAND_SYSTEM
/* Play sound 4, place the object on the map at the position's square,
   and run its kind-0x419 chained actions. */
int apply_mode_four_action(void far *owner,
                           qmajik_item far *position)
{
    play_sound_effect(QMAJIK_SOUND_HISS_HIGH_RANDOM);
    place_on_map(position->row, position->column, owner);
    run_tag_items(owner, QMAJIK_TAG_OWNER_RELEASE);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
char cursed_item_weld_message[] = "it welds itself on, you are cursed!";
#endif
#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
char still_webbed_message[] = "you are still stuck in the web";
#endif

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_ACTIVE_ACTOR_OFFSET))
/* The hero pointer (DGROUP+0x143, 0x406B3). */
#define active_record \
    (*(qmajik_actor far * volatile far *)(QMAJIK_GAME_DATA_BASE + \
                                         QMAJIK_HERO_POINTER_OFFSET))

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_EFFECT_ACTIONS
/* Cursed-equipment message: play sound 0x13 and, when the acting
   creature is the hero, announce the weld. */
int show_if_selected_record(void)
{
    play_sound_effect(QMAJIK_SOUND_PAIRS_REPEATED);
    if (selected_record == active_record)
        write_message_line(cursed_item_weld_message);
    return 0;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_ITEM_SYSTEM
/* Web handler: announce when the stuck creature is the hero, then
   charge it a full move's worth of banked turn credit. */
int update_active_record_value(qmajik_actor far *actor,
                               void far *unused_context)
{
    if (active_record == actor)
        write_message_line(still_webbed_message);
    actor->stored_moves += pace_after_effects(actor);
    return 1;
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_NAVIGATION
enum scrambled_actor_rule {
    SCRAMBLED_ACTOR_DECISION_ROLL = 10,
    SCRAMBLED_ACTOR_IDLE_LIMIT = 6
};

/* Random turn for a scrambled actor: six times in ten do nothing,
   otherwise walk one step in a random non-5 direction (5 = stand still).
   The effect record selects this handler but does not affect the choice. */
int choose_random_action(qmajik_actor far *actor,
                         qmajik_pool_record far *unused_effect)
{
    register int action;

    if (random_below(SCRAMBLED_ACTOR_DECISION_ROLL) <
        SCRAMBLED_ACTOR_IDLE_LIMIT)
        return 0;
    do {
    } while ((action = random_below(QMAJIK_DIRECTION_ROLL_FACES)) ==
             QMAJIK_DIRECTION_CENTER);
    return try_actor_direction_fallbacks(actor, action);
}
#endif

#if !defined(QMAJIK_SEGMENT) || QMAJIK_SEGMENT == QMAJIK_SEGMENT_STATUS_EFFECTS

enum protection_temperament_rule {
    PROTECTION_WARY_MINIMUM = 6,
    PROTECTION_LOW_MAXIMUM = 3
};

/* The creature whose turn is being taken (DGROUP+0x135, 0x406A5). */
#define selected_actor \
    (*(qmajik_actor far * far *) \
      (QMAJIK_GAME_DATA_BASE + QMAJIK_ACTIVE_ACTOR_OFFSET))

/* Effect-total callback: when the acting creature ranks wary or above
   (temperament >= 6), add the protection record's magnitude, telling
   the hero when the protection is its own. */
int add_high_level_value(void far *candidate,
                         qmajik_pool_record far *record,
                         int running_total)
{
    if (selected_actor->temperament >= PROTECTION_WARY_MINIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}

/* Effect-total callback: the counterpart for acting creatures ranked
   3 or below on the chase ladder (temperament <= 3). */
int add_low_level_value(void far *candidate,
                        qmajik_pool_record far *record,
                        int running_total)
{
    if (selected_actor->temperament <= PROTECTION_LOW_MAXIMUM) {
        if (active_record == candidate)
            write_message_line(feel_protected_message);
        return record->magnitude + running_total;
    }
    return running_total;
}
#endif

#undef active_record
#undef selected_record
/* ===== End inlined source: actutil.c ===== */
#undef QMAJIK_SEGMENT

/* ===== Begin inlined source: shield.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "cmddata.h"
/* Equipped-shield damage interception recovered from MAJIK.EXE. */

enum shield_block_rule {
    SHIELD_BLOCK_ROLL_FACES = 100,
    SHIELD_BLOCK_SKILL_MULTIPLIER = 2,
    SHIELD_BLOCK_DURABILITY_DIVISOR = 4,
    SHIELD_BLOCK_MINIMUM_DAMAGE = 1,
    SHIELD_BROKEN_QUALITY = 1
};
extern char far shared_message_buffer[];
#define shield_message_buffer shared_message_buffer

/* Give a readied, unbroken shield (slot 3; no kind-0x8e marker) a
   chance to soften incoming damage: under twice the dexterity total
   (tag 0x41e) it blocks (all but 1) or deflects (a random share),
   wearing the shield's quality down by a quarter of what it stopped.
   A worn-out shield gains the 0x8e broken marker, keeping its level
   as the magnitude, and is left at quality 1. Returns the damage
   that still lands. */
int intercept_damage_with_shield(qmajik_actor far *actor,
                                 register int amount)
{
    qmajik_pool_record far *broken;
    qmajik_item far *shield;
    int block_skill;         /* the dexterity total the block rolls against */
    register int absorbed;

    if (actor->equipment_slots != 0 &&
        (shield = actor->equipment_slots[QMAJIK_SHIELD_ARM_SLOT]) != 0 &&
        (broken = (qmajik_pool_record far *)
             find_record_by_kind(
                 shield->effects, QMAJIK_EFFECT_BROKEN_SHIELD)) == 0) {
        block_skill = total_actor_effect(
            actor, QMAJIK_TAG_DEXTERITY,
            actor->stats->base_stats[QMAJIK_AGILITY_BASE_STAT_INDEX]);
        if (random_below(SHIELD_BLOCK_ROLL_FACES) <
            block_skill * SHIELD_BLOCK_SKILL_MULTIPLIER) {
            if (shared_game_state.hero == actor) {
                strcpy(shield_message_buffer, cmd_shield_player_prefix);
            } else {
                sprintf(shield_message_buffer, cmd_shield_actor_prefix_format,
                        describe_related_owner(actor));
            }
            if (random_below(SHIELD_BLOCK_ROLL_FACES) <
                block_skill * SHIELD_BLOCK_SKILL_MULTIPLIER) {
                strcat(shield_message_buffer, cmd_shield_blocks);
                shield->quality -= amount / SHIELD_BLOCK_DURABILITY_DIVISOR;
                amount = SHIELD_BLOCK_MINIMUM_DAMAGE;
            } else {
                strcat(shield_message_buffer, cmd_shield_deflects);
                absorbed = amount - random_below(amount);
                shield->quality -=
                    absorbed / SHIELD_BLOCK_DURABILITY_DIVISOR;
                amount -= absorbed;
                amount = amount <= 0 ? SHIELD_BLOCK_MINIMUM_DAMAGE : amount;
            }
            strcat(shield_message_buffer, cmd_shield_blow_suffix);
            write_message_line(shield_message_buffer);

            if (shield->quality <= 0) {
                if (shared_game_state.hero == actor)
                    write_message_line(cmd_shield_broken_message);
                broken = (qmajik_pool_record far *)make_record(
                    QMAJIK_EFFECT_BROKEN_SHIELD,
                    0, shield->level, 0, 0);
                attach_generation_record(&shield->effects, broken, 0);
                shield->quality = SHIELD_BROKEN_QUALITY;
            }
        }
    }
    return amount;
}
/* ===== End inlined source: shield.c ===== */
/* ===== Begin inlined source: namecmd.c ===== */
#include "qapi.h"
#include "actors.h"
#include "cmddata.h"
/* Monster-or-item naming command. Recovered from MAJIK.EXE. */

/* Partial creature view: only the banked-move word at +0x24 is used. */
typedef qmajik_actor action_n_actor;


/* The 'n' command: ask whether to name a (m)onster or an (i)tem, run
   the chosen helper (nameacts.c), and charge one banked move when the
   naming succeeded. Escape backs out for free. */
int name_target(action_n_actor far *actor)
{
    register int key;
    register int naming_result;

    clear_message_area();
    key = 0;
    naming_result = 0;
    while (key != 'm' && key != 'i' && key != 27) {
        write_message_line(cmd_name_target_prompt);
        key = read_and_echo_key();
    }
    if (key == 27)
        return 0;
    if (key == 'm')
        naming_result = action_n_name_monster(actor);
    else if (key == 'i')
        naming_result = action_n_name_item(actor);
    if (naming_result != 0)
        ++actor->stored_moves;
    return naming_result;
}
/* ===== End inlined source: namecmd.c ===== */
/* ===== Begin inlined source: nameacts.c ===== */
#include "qapi.h"
#include "gstate.h"
#include "menus.h"
#include "cmddata.h"
/* Monster and item naming keyboard helpers recovered from MAJIK.EXE. */

enum naming_storage_rule {
    NAMING_NAME_SLOT_COUNT = 40,
    NAMING_NAME_BYTES = 40,
    NAMING_NAME_LAST_CHARACTER = 39,
    NAMING_GIVEN_NAME_RECORD_KIND = QMAJIK_EFFECT_CREATURE_NAME
};

#define NAMING_ACTOR_LIST_POINTER_OFFSET 4U
#define NAMING_NAME_STORAGE_OFFSET 16944U

enum naming_choice_key {
    NAMING_CHANGE_KEY = 'c',
    NAMING_DELETE_KEY = 'd',
    NAMING_FLOOR_KEY = 'f',
    NAMING_EQUIPMENT_KEY = 'e'
};

struct naming_target_input {
    int row;
    int column;
    int typed_length;
};

#define naming_map \
    (*(qmajik_index_row far * far *) \
         (QMAJIK_GAME_DATA_BASE + QMAJIK_GRID_POINTER_OFFSET))
typedef qmajik_actor far * far *naming_actor_table;
typedef qmajik_item far * far *naming_item_table;
extern unsigned char floor_list_table;
#define cell_actor_lists \
    (*(naming_actor_table *) \
         (&floor_list_table + NAMING_ACTOR_LIST_POINTER_OFFSET))
#define cell_item_lists \
    (*(naming_item_table *)&floor_list_table)
extern unsigned char item_definition_data;
#define name_slots \
    ((char far * far *)(&item_definition_data + NAMING_NAME_STORAGE_OFFSET))
extern int menu_list_count;
extern unsigned char far menu_display_data;
#define menu_list_count \
    QMAJIK_MENU_LIST_COUNT_FAR(menu_display_data)
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer


/* Name (or rename, or forget) the monster on a picked square. Names
   live in forty 40-byte slots (item_definition_data+16944); a kind-0x95 record on
   the monster carries its slot index. An already-named monster offers
   (c)hange or (d)elete first. */
int action_n_name_monster(qmajik_actor far *actor)
{
    char far *destination_name;
    qmajik_actor far *target_monster;
    qmajik_pool_record far *name_record;
    int far *row_pointer;
    int far *column_pointer;
    struct naming_target_input target_input;
    register int available_name_slot;
    register int choice_key;

    available_name_slot = 0;
    while (available_name_slot < NAMING_NAME_SLOT_COUNT) {
        if (name_slots[available_name_slot][0] == 0)
            break;
        ++available_name_slot;
    }
    if (available_name_slot == NAMING_NAME_SLOT_COUNT) {
        write_message_line(cmd_name_storage_full);
        goto monster_naming_failed;
    }

    target_input.row = 0;
    target_input.column = 0;
    row_pointer = &target_input.row;
    column_pointer = &target_input.column;
    if (pick_map_target(actor, row_pointer, column_pointer) == 0) {
        write_message_line(cmd_cast_aborted);
        goto monster_naming_failed;
    }

    target_monster = cell_actor_lists[
        naming_map[*row_pointer][*column_pointer].creature];
    if (target_monster == 0) {
        write_message_line(cmd_name_no_monster);
        goto monster_naming_failed;
    }

    name_record = (qmajik_pool_record far *)find_record_by_kind(
        target_monster->effects, NAMING_GIVEN_NAME_RECORD_KIND);
    if (name_record != 0) {
        choice_key = NAMING_FLOOR_KEY;
        while (choice_key != NAMING_CHANGE_KEY &&
               choice_key != NAMING_DELETE_KEY &&
               choice_key != QMAJIK_KEY_ESCAPE) {
            write_message_line(cmd_name_existing_action_prompt);
            choice_key = read_and_echo_key();
        }
        if (choice_key == QMAJIK_KEY_ESCAPE)
            goto monster_naming_failed;
        if (choice_key == NAMING_DELETE_KEY) {
            clear_bytes(name_slots[name_record->magnitude],
                        NAMING_NAME_BYTES);
            detach_and_free_effect(target_monster, name_record);
            goto monster_naming_succeeded;
        }
    }

    write_message_line(cmd_name_monster_prompt);
    read_text_input(message_buffer);
    target_input.typed_length = strlen(message_buffer);
    if (target_input.typed_length != 0)
        goto have_monster_name;
monster_naming_failed:
    return 0;

have_monster_name:
    message_buffer[NAMING_NAME_LAST_CHARACTER] = 0;

    if (name_record != 0) {
        write_message_line(cmd_name_changing_monster);
        clear_bytes(name_slots[name_record->magnitude], NAMING_NAME_BYTES);
        destination_name = name_slots[name_record->magnitude];
    } else {
        destination_name = name_slots[available_name_slot];
        name_record = (qmajik_pool_record far *)make_record(
            NAMING_GIVEN_NAME_RECORD_KIND, 0, available_name_slot, 0, 0);
        attach_generation_record(&target_monster->effects, name_record, 0);
    }
    strcpy(destination_name, message_buffer);

monster_naming_succeeded:
    return 1;
}

/* Name (or rename, or forget) an item chosen from the floor pile
   underfoot or from the worn equipment; the same forty name slots
   and kind-0x95 record scheme as monster naming. */
int action_n_name_item(qmajik_actor far *actor)
{
    char far *destination_name;
    qmajik_item far *target_item;
    qmajik_pool_record far *name_record;
    int typed_name_length;
    register int choice_key;
    register int available_name_slot;

    available_name_slot = 0;
    while (available_name_slot < NAMING_NAME_SLOT_COUNT) {
        if (name_slots[available_name_slot][0] == 0)
            break;
        ++available_name_slot;
    }
    if (available_name_slot == NAMING_NAME_SLOT_COUNT) {
        write_message_line(cmd_name_storage_full);
        goto item_naming_failed;
    }

    choice_key = 0;
    while (choice_key != NAMING_FLOOR_KEY &&
           choice_key != NAMING_EQUIPMENT_KEY &&
           choice_key != QMAJIK_KEY_ESCAPE) {
        write_message_line(cmd_name_item_location_prompt);
        choice_key = getch();
    }
    if (choice_key == QMAJIK_KEY_ESCAPE)
        goto item_naming_failed;

    if (choice_key == NAMING_FLOOR_KEY) {
        target_item = cell_item_lists[
            naming_map[actor->row][actor->column].floor_list];
        if (target_item == 0) {
            write_message_line(cmd_name_no_item);
            goto item_naming_failed;
        }
        clear_screen_entries();
        while (target_item != 0) {
            add_text_list_entry(target_item, 0);
            while ((target_item->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                target_item = target_item->next;
            target_item = target_item->next;
        }
        target_item = select_menu_list_record(cmd_name_item_prompt, 0);
        if (target_item == 0) {
            write_message_line(cmd_operate_nothing_chosen);
            goto item_naming_failed;
        }
    }

    if (choice_key == NAMING_EQUIPMENT_KEY) {
        clear_screen_entries();
        draw_actor_inventory(actor, 0);
        target_item = select_menu_list_record(cmd_name_item_prompt, 0);
        if (menu_list_count == 0) {
            write_message_line(cmd_name_no_equipment);
            goto item_naming_failed;
        }
        if (target_item == 0)
            goto item_naming_failed;
    }

    name_record = (qmajik_pool_record far *)find_record_by_kind(
        target_item->effects, NAMING_GIVEN_NAME_RECORD_KIND);
    if (name_record != 0) {
        choice_key = NAMING_FLOOR_KEY;
        while (choice_key != NAMING_CHANGE_KEY &&
               choice_key != NAMING_DELETE_KEY &&
               choice_key != QMAJIK_KEY_ESCAPE) {
            write_message_line(cmd_name_existing_action_prompt);
            choice_key = read_and_echo_key();
        }
        if (choice_key == QMAJIK_KEY_ESCAPE)
            goto item_naming_failed;
        if (choice_key == NAMING_DELETE_KEY) {
            clear_bytes(name_slots[name_record->magnitude],
                        NAMING_NAME_BYTES);
            detach_and_free_object_run(target_item, name_record);
            goto item_naming_succeeded;
        }
    }

    write_message_line(cmd_name_monster_prompt);
    read_text_input(message_buffer);
    typed_name_length = strlen(message_buffer);
    if (typed_name_length != 0)
        goto have_item_name;
item_naming_failed:
    return 0;

have_item_name:
    message_buffer[NAMING_NAME_LAST_CHARACTER] = 0;

    if (name_record != 0) {
        write_message_line(cmd_name_changing_item);
        clear_bytes(name_slots[name_record->magnitude], NAMING_NAME_BYTES);
        destination_name = name_slots[name_record->magnitude];
    } else {
        destination_name = name_slots[available_name_slot];
        name_record = (qmajik_pool_record far *)make_record(
            NAMING_GIVEN_NAME_RECORD_KIND, 0, available_name_slot, 0, 0);
        attach_generation_record(&target_item->effects, name_record, 0);
    }
    strcpy(destination_name, message_buffer);

item_naming_succeeded:
    return 1;
}

#undef menu_list_count
#undef naming_map
/* ===== End inlined source: nameacts.c ===== */
