#include "qapi.h"
#include "gstate.h"
#include "menus.h"
/* Monster and item naming keyboard helpers recovered from MAJIK.EXE. */

enum naming_storage_rule {
    NAMING_NAME_SLOT_COUNT = 40,
    NAMING_NAME_BYTES = 40,
    NAMING_NAME_LAST_CHARACTER = 39,
    NAMING_GIVEN_NAME_RECORD_KIND = QMAJIK_EFFECT_CREATURE_NAME
};

#define NAMING_ACTOR_LIST_POINTER_OFFSET 4U
#define NAMING_NAME_STORAGE_OFFSET 16944U

enum naming_message_offset {
    NAMING_ABORTED_TEXT_OFFSET = 370,
    NAMING_NOTHING_CHOSEN_TEXT_OFFSET = 596,
    NAMING_FULL_TEXT_OFFSET = 2703,
    NAMING_NO_MONSTER_TEXT_OFFSET = 2738,
    NAMING_CHANGE_PROMPT_OFFSET = 2756,
    NAMING_NAME_PROMPT_OFFSET = 2795,
    NAMING_CHANGING_MONSTER_TEXT_OFFSET = 2807,
    NAMING_ITEM_LOCATION_PROMPT_OFFSET = 2831,
    NAMING_NO_ITEM_TEXT_OFFSET = 2876,
    NAMING_ITEM_PROMPT_OFFSET = 2890,
    NAMING_NO_EQUIPMENT_TEXT_OFFSET = 2902,
    NAMING_CHANGING_ITEM_TEXT_OFFSET = 2923
};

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

#ifndef __clang__
extern int write_message_line(char far *text);
#endif
#ifndef __clang__
extern int pick_map_target();
#endif
#ifndef __clang__
extern int read_and_echo_key(void);
#endif
#ifndef __clang__
extern int getch(void);
#endif
#ifndef __clang__
extern int clear_bytes(char far *where, int count);
#endif
#ifndef __clang__
extern void detach_and_free_effect();
#endif
#ifndef __clang__
extern int detach_and_free_object_run();
#endif
#ifndef __clang__
extern char far *read_text_input(char far *text);
#endif
#ifndef __clang__
extern int strlen(char far *text);
#endif
#ifndef __clang__
extern int clear_screen_entries(void);
#endif
#ifndef __clang__
extern int add_text_list_entry(void far *object, char far *suffix);
#endif
#ifndef __clang__
extern void far *select_menu_list_record(char far *prompt, int silent);
#endif
#ifndef __clang__
extern void draw_actor_inventory();
#endif

#ifdef QMAJIK_COMMAND_DATA_OWNER
#define naming_aborted ((char near *)NAMING_ABORTED_TEXT_OFFSET)
#define naming_nothing_chosen \
    ((char near *)NAMING_NOTHING_CHOSEN_TEXT_OFFSET)
#define naming_full ((char near *)NAMING_FULL_TEXT_OFFSET)
#define naming_no_monster ((char near *)NAMING_NO_MONSTER_TEXT_OFFSET)
#define naming_change_prompt ((char near *)NAMING_CHANGE_PROMPT_OFFSET)
#define naming_what_name ((char near *)NAMING_NAME_PROMPT_OFFSET)
#define naming_changing_monster \
    ((char near *)NAMING_CHANGING_MONSTER_TEXT_OFFSET)
#define naming_item_location \
    ((char near *)NAMING_ITEM_LOCATION_PROMPT_OFFSET)
#define naming_no_item ((char near *)NAMING_NO_ITEM_TEXT_OFFSET)
#define naming_what_item ((char near *)NAMING_ITEM_PROMPT_OFFSET)
#define naming_no_equipment \
    ((char near *)NAMING_NO_EQUIPMENT_TEXT_OFFSET)
#define naming_changing_item \
    ((char near *)NAMING_CHANGING_ITEM_TEXT_OFFSET)
#else
static char naming_aborted[] = "aborted";
static char naming_nothing_chosen[] = "nothing chosen";
static char naming_full[] = "you can't remember that many names";
static char naming_no_monster[] = "no monster there!";
static char naming_change_prompt[] =
    "(c)hange name or (d)elete name, <esc> ";
static char naming_what_name[] = "what name? ";
static char naming_changing_monster[] = "changing monster's name";
static char naming_item_location[] =
    "name item on (f)loor or in your (e)quipment?";
static char naming_no_item[] = "no item here!";
static char naming_what_item[] = "name what? ";
static char naming_no_equipment[] = "not wearing anything";
static char naming_changing_item[] = "changing item's name";
#endif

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
        write_message_line(naming_full);
        goto monster_naming_failed;
    }

    target_input.row = 0;
    target_input.column = 0;
    row_pointer = &target_input.row;
    column_pointer = &target_input.column;
    if (pick_map_target(actor, row_pointer, column_pointer) == 0) {
        write_message_line(naming_aborted);
        goto monster_naming_failed;
    }

    target_monster = cell_actor_lists[
        naming_map[*row_pointer][*column_pointer].creature];
    if (target_monster == 0) {
        write_message_line(naming_no_monster);
        goto monster_naming_failed;
    }

    name_record = (qmajik_pool_record far *)find_record_by_kind(
        target_monster->effects, NAMING_GIVEN_NAME_RECORD_KIND);
    if (name_record != 0) {
        choice_key = NAMING_FLOOR_KEY;
        while (choice_key != NAMING_CHANGE_KEY &&
               choice_key != NAMING_DELETE_KEY &&
               choice_key != QMAJIK_KEY_ESCAPE) {
            write_message_line(naming_change_prompt);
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

    write_message_line(naming_what_name);
    read_text_input(message_buffer);
    target_input.typed_length = strlen(message_buffer);
    if (target_input.typed_length != 0)
        goto have_monster_name;
monster_naming_failed:
    return 0;

have_monster_name:
    message_buffer[NAMING_NAME_LAST_CHARACTER] = 0;

    if (name_record != 0) {
        write_message_line(naming_changing_monster);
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
        write_message_line(naming_full);
        goto item_naming_failed;
    }

    choice_key = 0;
    while (choice_key != NAMING_FLOOR_KEY &&
           choice_key != NAMING_EQUIPMENT_KEY &&
           choice_key != QMAJIK_KEY_ESCAPE) {
        write_message_line(naming_item_location);
        choice_key = getch();
    }
    if (choice_key == QMAJIK_KEY_ESCAPE)
        goto item_naming_failed;

    if (choice_key == NAMING_FLOOR_KEY) {
        target_item = cell_item_lists[
            naming_map[actor->row][actor->column].floor_list];
        if (target_item == 0) {
            write_message_line(naming_no_item);
            goto item_naming_failed;
        }
        clear_screen_entries();
        while (target_item != 0) {
            add_text_list_entry(target_item, 0);
            while ((target_item->flags & QMAJIK_RECORD_RUN_CONTINUES) != 0)
                target_item = target_item->next;
            target_item = target_item->next;
        }
        target_item = select_menu_list_record(naming_what_item, 0);
        if (target_item == 0) {
            write_message_line(naming_nothing_chosen);
            goto item_naming_failed;
        }
    }

    if (choice_key == NAMING_EQUIPMENT_KEY) {
        clear_screen_entries();
        draw_actor_inventory(actor, 0);
        target_item = select_menu_list_record(naming_what_item, 0);
        if (menu_list_count == 0) {
            write_message_line(naming_no_equipment);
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
            write_message_line(naming_change_prompt);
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

    write_message_line(naming_what_name);
    read_text_input(message_buffer);
    typed_name_length = strlen(message_buffer);
    if (typed_name_length != 0)
        goto have_item_name;
item_naming_failed:
    return 0;

have_item_name:
    message_buffer[NAMING_NAME_LAST_CHARACTER] = 0;

    if (name_record != 0) {
        write_message_line(naming_changing_item);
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
