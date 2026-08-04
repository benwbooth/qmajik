#include "gstate.h"
/* Monster and item naming keyboard helpers recovered from MAJIK.EXE. */

/* Record header view of the given-name record (kind 0x95): the
   magnitude indexes the forty 40-byte name slots. */
struct naming_record {
    struct naming_record far *next;
    struct naming_record far *previous;
    int kind;                   /* +0x08: 0x95 on a given-name record */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int name_index;             /* +0x12: magnitude - which name slot holds the name */
};

/* Item record (recomp/NAMING.md item family). */
struct naming_item {
    struct naming_item far *next;
    struct naming_item far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10: bit 0 groups followers */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct naming_record far *effects;  /* +0x14: the item's effect chain */
};

/* Creature record (catalog 3). */
struct naming_actor {
    struct naming_actor far *next;      /* +0x00 */
    struct naming_actor far *previous;  /* +0x04 */
    struct naming_record far *effects;  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    void far *pack;                     /* +0x18: pack chain */
    void far *hands;                    /* +0x1c: equipment-slot pointers */
    void far *pending_cast;             /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b */
    unsigned char column;               /* +0x2c */
};

/* One 8-byte grid entry (catalog 9). */
struct naming_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct naming_map_cell naming_map_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct naming_shared_state {
    char game_state_head[0x108];        /* DGROUP prefix, steps, glyphs, images */
    naming_map_row far *map;            /* +0x108: the 100x50 grid */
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

/* Name (or rename, or forget) the monster on a picked square. Names
   live in forty 40-byte slots (nd003a+16944); a kind-0x95 record on
   the monster carries its slot index. An already-named monster offers
   (c)hange or (d)elete first. */
int action_n_name_monster(struct naming_actor far *actor)
{
    char far *chosen_name;
    struct naming_actor far *monster;
    struct naming_record far *record;
    int far *row_pointer;
    int far *column_pointer;
    int coordinates[3];             /* row, column, then the typed length */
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
        monster->effects, 0x95);
    if (record != 0) {
        key = 'f';
        while (key != 'c' && key != 'd' && key != 27) {
            write_message_line(naming_change_prompt);
            key = read_and_echo_key();
        }
        if (key == 27)
            goto failed;
        if (key == 'd') {
            clear_bytes(name_slots[record->name_index], 40);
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
        clear_bytes(name_slots[record->name_index], 40);
        chosen_name = name_slots[record->name_index];
    } else {
        chosen_name = name_slots[free_index];
        record = (struct naming_record far *)create_word_record(
            0x95, 0, free_index, 0, 0);
        attach_generation_record(&monster->effects, record, 0);
    }
    strcpy(chosen_name, message_buffer);

succeeded:
    return 1;
}

/* Name (or rename, or forget) an item chosen from the floor pile
   underfoot or from the worn equipment; the same forty name slots
   and kind-0x95 record scheme as monster naming. */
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
        item->effects, 0x95);
    if (record != 0) {
        key = 'f';
        while (key != 'c' && key != 'd' && key != 27) {
            write_message_line(naming_change_prompt);
            key = read_and_echo_key();
        }
        if (key == 27)
            goto failed;
        if (key == 'd') {
            clear_bytes(name_slots[record->name_index], 40);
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
        clear_bytes(name_slots[record->name_index], 40);
        chosen_name = name_slots[record->name_index];
    } else {
        chosen_name = name_slots[free_index];
        record = (struct naming_record far *)create_word_record(
            0x95, 0, free_index, 0, 0);
        attach_generation_record(&item->effects, record, 0);
    }
    strcpy(chosen_name, message_buffer);

succeeded:
    return 1;
}

#undef menu_list_count
