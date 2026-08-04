#include "gstate.h"
/* Monster and item naming keyboard helpers recovered from MAJIK.EXE. */

struct naming_record {
    struct naming_record far *next;
    struct naming_record far *previous;
    int kind;
    char unused_000a[8];
    int amount;
};

struct naming_item {
    struct naming_item far *next;
    struct naming_item far *previous;
    int kind;
    char unused_000a[6];
    unsigned int flags;
    unsigned char type;
    unsigned char category;
    struct naming_record far *records;
};

struct naming_actor {
    char unused_0000[8];
    struct naming_record far *records;
    char unused_000c[0x0f];
    struct naming_item far *items;
    char unused_001f[0x0c];
    unsigned char row;
    unsigned char column;
};

struct naming_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct naming_map_cell naming_map_row[50];

struct naming_shared_state {
    char unused_0000[0x108];
    naming_map_row far *map;
};

#define glyph_shared \
    (*(struct naming_shared_state *)QMAJIK_GAME_DATA_BASE)
typedef struct naming_actor far * far *naming_actor_table;
typedef struct naming_item far * far *naming_item_table;
extern unsigned char actor_detach_error;
#define glyph_actor_lists \
    (*(naming_actor_table *)(&actor_detach_error + 4U))
#define special_object_lists \
    (*(naming_item_table *)&actor_detach_error)
extern unsigned char nd003a;
#define name_slots ((char far * far *)(&nd003a + 16944U))
extern int menu_list_count;
extern unsigned char far nd005;
#define menu_list_count (*(int far *)(&nd005 + 3780))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer

extern int write_message_line(char far *text);
extern int pick_map_target();
extern int read_and_echo_key(void);
extern int getch(void);
extern int clear_bytes(char far *where, int count);
extern void remove_actor_effect_chain();
extern int detach_and_free_object_run();
extern char far *read_text_input(char far *text);
extern int strlen(char far *text);
extern int clear_screen_entries(void);
extern int add_text_list_entry(void far *object, char far *suffix);
extern void far *select_menu_list_record(char far *prompt, int silent);
extern void draw_actor_inventory();

#ifdef QMAJIK_NATIVE_DATA_C172
#define naming_aborted ((char near *)370)
#define naming_nothing_chosen ((char near *)596)
#define naming_full ((char near *)2703)
#define naming_no_monster ((char near *)2738)
#define naming_change_prompt ((char near *)2756)
#define naming_what_name ((char near *)2795)
#define naming_changing_monster ((char near *)2807)
#define naming_item_location ((char near *)2831)
#define naming_no_item ((char near *)2876)
#define naming_what_item ((char near *)2890)
#define naming_no_equipment ((char near *)2902)
#define naming_changing_item ((char near *)2923)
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

int action_n_name_monster(struct naming_actor far *actor)
{
    char far *chosen_name;
    struct naming_actor far *monster;
    struct naming_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int coordinates[3];
    register int free_index;
    register int key;

    free_index = 0;
    while (free_index < 40) {
        if (name_slots[free_index][0] == 0)
            break;
        ++free_index;
    }
    if (free_index == 40) {
        write_message_line(naming_full);
        goto failed;
    }

    coordinates[0] = 0;
    coordinates[1] = 0;
    row_pointer = &coordinates[0];
    column_pointer = &coordinates[1];
    if (pick_map_target(actor, row_pointer, column_pointer) == 0) {
        write_message_line(naming_aborted);
        goto failed;
    }

    monster = glyph_actor_lists[
        glyph_shared.map[*row_pointer][*column_pointer].actor_list];
    if (monster == 0) {
        write_message_line(naming_no_monster);
        goto failed;
    }

    record = (struct naming_record far *)find_record_by_key_8(
        monster->records, 0x95);
    if (record != 0) {
        key = 'f';
        while (key != 'c' && key != 'd' && key != 27) {
            write_message_line(naming_change_prompt);
            key = read_and_echo_key();
        }
        if (key == 27)
            goto failed;
        if (key == 'd') {
            clear_bytes(name_slots[record->amount], 40);
            remove_actor_effect_chain(monster, record);
            goto succeeded;
        }
    }

    write_message_line(naming_what_name);
    read_text_input(message_buffer);
    coordinates[2] = strlen(message_buffer);
    if (coordinates[2] != 0)
        goto have_monster_name;
failed:
    return 0;

have_monster_name:
    message_buffer[39] = 0;

    if (record != 0) {
        write_message_line(naming_changing_monster);
        clear_bytes(name_slots[record->amount], 40);
        chosen_name = name_slots[record->amount];
    } else {
        chosen_name = name_slots[free_index];
        record = (struct naming_record far *)create_word_record(
            0x95, 0, free_index, 0, 0);
        attach_generation_record(&monster->records, record, 0);
    }
    strcpy(chosen_name, message_buffer);

succeeded:
    return 1;
}

int action_n_name_item(struct naming_actor far *actor)
{
    char far *chosen_name;
    struct naming_item far *item;
    struct naming_record far *record;
    int length;
    register int key;
    register int free_index;

    free_index = 0;
    while (free_index < 40) {
        if (name_slots[free_index][0] == 0)
            break;
        ++free_index;
    }
    if (free_index == 40) {
        write_message_line(naming_full);
        goto failed;
    }

    key = 0;
    while (key != 'f' && key != 'e' && key != 27) {
        write_message_line(naming_item_location);
        key = getch();
    }
    if (key == 27)
        goto failed;

    if (key == 'f') {
        item = special_object_lists[
            glyph_shared.map[actor->row][actor->column].object_list];
        if (item == 0) {
            write_message_line(naming_no_item);
            goto failed;
        }
        clear_screen_entries();
        while (item != 0) {
            add_text_list_entry(item, 0);
            while ((item->flags & 1) != 0)
                item = item->next;
            item = item->next;
        }
        item = select_menu_list_record(naming_what_item, 0);
        if (item == 0) {
            write_message_line(naming_nothing_chosen);
            goto failed;
        }
    }

    if (key == 'e') {
        clear_screen_entries();
        draw_actor_inventory(actor, 0);
        item = select_menu_list_record(naming_what_item, 0);
        if (menu_list_count == 0) {
            write_message_line(naming_no_equipment);
            goto failed;
        }
        if (item == 0)
            goto failed;
    }

    record = (struct naming_record far *)find_record_by_key_8(
        item->records, 0x95);
    if (record != 0) {
        key = 'f';
        while (key != 'c' && key != 'd' && key != 27) {
            write_message_line(naming_change_prompt);
            key = read_and_echo_key();
        }
        if (key == 27)
            goto failed;
        if (key == 'd') {
            clear_bytes(name_slots[record->amount], 40);
            detach_and_free_object_run(item, record);
            goto succeeded;
        }
    }

    write_message_line(naming_what_name);
    read_text_input(message_buffer);
    length = strlen(message_buffer);
    if (length != 0)
        goto have_item_name;
failed:
    return 0;

have_item_name:
    message_buffer[39] = 0;

    if (record != 0) {
        write_message_line(naming_changing_item);
        clear_bytes(name_slots[record->amount], 40);
        chosen_name = name_slots[record->amount];
    } else {
        chosen_name = name_slots[free_index];
        record = (struct naming_record far *)create_word_record(
            0x95, 0, free_index, 0, 0);
        attach_generation_record(&item->records, record, 0);
    }
    strcpy(chosen_name, message_buffer);

succeeded:
    return 1;
}

#undef menu_list_count
