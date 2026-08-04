#include "gstate.h"
/* Lowercase-O open/close-adjacent-object action recovered from MAJIK.EXE. */

/* Pool record header (recomp/NAMING.md); only walked by kind here. */
struct operate_record {
    struct operate_record far *next;
    struct operate_record far *previous;
    unsigned int kind;          /* +0x08: 0x53 open, 0x54 closed, 0x55 hidden */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    unsigned int magnitude;     /* +0x12 */
};

/* Item record (recomp/NAMING.md item family). */
struct operate_item {
    struct operate_item far *next;
    struct operate_item far *previous;
    int level;                  /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;          /* +0x0d */
    unsigned char column;       /* +0x0e */
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct operate_record far *effects; /* +0x14: the item's effect chain */
};

/* Creature record (catalog 3). */
struct operate_actor {
    struct operate_actor far *next;     /* +0x00 */
    struct operate_actor far *previous; /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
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
    unsigned char state_flags;          /* +0x2d */
    unsigned char glyph;                /* +0x2e */
    unsigned char temperament;          /* +0x2f */
    unsigned char modes;                /* +0x30: 0x10 flying */
};

/* One 8-byte grid entry (catalog 9). */
struct operate_map_cell {
    unsigned int object_list;
    unsigned int actor_list;
    unsigned int field_list;
    unsigned int terrain_definition;
};

typedef struct operate_map_cell operate_map_row[50];

/* Game-state block at DS 4057 (catalog 11). */
struct operate_shared_state {
    char glyph_and_view_size[0x10];     /* DGROUP prefix, chosen glyph, view size */
    int direction_columns[10];
    int direction_rows[10];
    char glyph_and_image_state[0xd0];   /* +0x38 output glyph, map flag, images */
    operate_map_row far *map;           /* +0x108: the 100x50 grid */
};

extern unsigned char nd000a;
extern unsigned char actor_detach_error;
extern char far shared_message_buffer[];
#define operate_column_delta ((int far *)(&nd000a - 20))
#define operate_row_delta ((int far *)(&nd000a))
#define operate_map \
    (*(operate_map_row far * far *)(QMAJIK_GAME_DATA_BASE + 264U))
#define special_object_lists \
    (*(struct operate_item far * far * far *)&actor_detach_error)
#define glyph_actor_lists \
    (*(struct operate_actor far * far * far *) \
         (&actor_detach_error + 4U))
#define message_buffer shared_message_buffer

extern int write_message_line(char far *message);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int choose_actor_direction(struct operate_actor far *actor);
#endif
extern int actor_minimum_value(void far *actor);
extern int position_in_bounds(int row, int column);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
extern int getch(void);
#ifdef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int close_special_object();
extern int use_sparkling_fountain();
#else
extern int close_special_object(struct operate_actor far *actor,
                                struct operate_item far *item);
extern int use_sparkling_fountain(struct operate_actor far *actor,
                                  struct operate_item far *item);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define operate_flying ((char near *)&nd006 + 520)
#define operate_monster ((char near *)&nd006 + 555)
#define operate_bounds ((char near *)&nd006 + 582)
#define operate_nothing_chosen ((char near *)&nd006 + 596)
#define operate_close ((char near *)&nd006 + 611)
#define operate_bad_key ((char near *)&nd006 + 621)
#define operate_question ((char near *)&nd006 + 204)
#define operate_open ((char near *)&nd006 + 641)
#define operate_nothing ((char near *)&nd006 + 650)
#else
static char operate_flying[] = "can't operate things while flying!";
static char operate_monster[] = "the monster is in the way!";
static char operate_bounds[] = "out of bounds";
static char operate_nothing_chosen[] = "nothing chosen";
static char operate_close[] = "close the";
static char operate_bad_key[] = "please enter y or n";
static char operate_question[] = "?";
static char operate_open[] = "open the";
static char operate_nothing[] = "nothing to operate";
#endif

/* The 'o' command: pick a direction, then walk the items on the chosen
   square offering to close whatever stands open (kind 0x53) or open
   whatever stands closed (kind 0x54); hidden items (kind 0x55) are
   passed over. With a single candidate no confirmation is asked. */
int action_o(struct operate_actor far *actor)
{
    int target_row;
    int target_column;
    struct operate_item far *item;
    register int key;               /* the direction, then the y/n answer */
    register int single_item;

    if ((actor->modes & 0x10) != 0) {
        write_message_line(operate_flying);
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
            operate_map[target_row][target_column].actor_list] != 0) {
        write_message_line(operate_monster);
        actor->stored_moves += actor_minimum_value(actor);
        goto succeeded;
    }
    if (position_in_bounds(target_row, target_column) != 0) {
        item = special_object_lists[
            operate_map[target_row][target_column].object_list];
        if (item == 0) {
            write_message_line(operate_nothing_chosen);
            goto failed;
        }
    } else {
        write_message_line(operate_bounds);
        goto failed;
    }
    if (item->next == 0)
        single_item = 1;
    goto item_condition;

item_loop:
    if (find_record_by_key_8(item->effects, 0x55) != 0)
        goto next_item;
    if (find_record_by_key_8(item->effects, 0x53) != 0) {
        if (single_item == 0) {
            strcpy(message_buffer, operate_close);
            strcat(message_buffer, format_item_display_name(item));
            strcat(message_buffer, operate_question);
            write_message_line(message_buffer);
            while ((key = getch()) != 'y' && key != 'n')
                write_message_line(operate_bad_key);
        }
        if (key == 'y' || single_item != 0) {
            close_special_object(actor, item);
            goto succeeded;
        }
        goto next_item;
    }

    if (find_record_by_key_8(item->effects, 0x54) == 0)
        goto next_item;
    if (single_item == 0) {
        strcpy(message_buffer, operate_open);
        strcat(message_buffer, format_item_display_name(item));
        strcat(message_buffer, operate_question);
        write_message_line(message_buffer);
        while ((key = getch()) != 'y' && key != 'n')
            write_message_line(operate_bad_key);
    }
    if (key == 'y' || single_item != 0) {
        use_sparkling_fountain(actor, item);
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
    write_message_line(operate_nothing);
failed:
    return 0;
}

#undef message_buffer
#undef glyph_actor_lists
#undef special_object_lists
#undef operate_map
#undef operate_row_delta
#undef operate_column_delta
