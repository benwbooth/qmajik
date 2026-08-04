#include "gstate.h"
/* Q quaff action recovered from MAJIK.EXE. */

/* Effect record (recomp/NAMING.md): searched by its kind word; the
   kind-10 quantity record keeps its count in the magnitude word. */
struct quaff_effect {
    struct quaff_effect far *next;
    struct quaff_effect far *previous;
    unsigned int kind;              /* +0x08 searched by find_record_by_key_8 */
    unsigned int handler;           /* +0x0a */
    unsigned int flags;             /* +0x0c */
    unsigned int tag;               /* +0x0e */
    unsigned int strength;          /* +0x10 */
    int quantity;                   /* +0x12 magnitude; the kind-10 record's count */
};

/* Item record (catalog 6). */
struct quaff_item {
    struct quaff_item far *next;
    struct quaff_item far *previous;
    int level;                      /* +0x08 the clamped level the factory fills */
    unsigned char quality;          /* +0x0a */
    unsigned char appearance;       /* +0x0b */
    unsigned char grade;            /* +0x0c */
    unsigned char row;              /* +0x0d the square it lies on */
    unsigned char column;           /* +0x0e */
    unsigned char variant;          /* +0x0f variant within the kind's descriptors */
    unsigned int flags;             /* +0x10 */
    unsigned char kind;             /* +0x12 kind within the class table */
    unsigned char class;            /* +0x13 which class table */
    struct quaff_effect far *effects;   /* +0x14 the item's effect chain */
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand, left hand, shield arm. */
struct quaff_hands {
    struct quaff_item far *right_hand;
    struct quaff_item far *left_hand;
    struct quaff_item far *shield_arm;
};

/* Head of the 28-byte stats block (catalog 4): six working copies,
   then the six base stats; the fumble check totals effect 0x41e over
   the second. */
struct quaff_stats {
    unsigned char stat_copy[6];
    unsigned char base_stat_first;
    unsigned char base_stat_second;
};

/* Creature record (catalog 3). */
struct quaff_actor {
    struct quaff_actor far *next;
    struct quaff_actor far *previous;
    struct quaff_effect far *effects;   /* +0x08 the creature's effect chain */
    void far *owner;                    /* +0x0c the creature it is tamed to */
    void far *quarry;                   /* +0x10 */
    struct quaff_stats far *stats;      /* +0x14 */
    struct quaff_item far *pack;        /* +0x18 carried-inventory chain */
    struct quaff_hands far *hands;      /* +0x1c equipment-slot pointers */
    void far *spare_pointer;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                   /* +0x24 action cost accumulator */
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
    unsigned char modes;                /* +0x30 bit 0x4: the shopkeeper is watching */
};

/* Grid entry (catalog 9): word indexes into the list tables. */
struct quaff_map_cell {
    unsigned int floor_list;        /* +0x00 indexes the floor lists (0x4_0ACA) */
    unsigned int creature;          /* +0x02 indexes the creature lists (0x4_0ACE) */
    unsigned int record_list;       /* +0x04 indexes the record lists (0x4_0AD2) */
    unsigned int terrain;           /* +0x06 the position's kind word */
};

typedef struct quaff_map_cell quaff_map_row[50];

/* Game-state view (catalog 11). */
struct quaff_shared_state {
    char game_state_head[0x108];
    quaff_map_row far *map;                 /* +0x108 grid pointer */
    char view_and_event_state[0x37];        /* +0x10c view corner, clock, events ... */
    struct quaff_actor far *hero;           /* +0x143 the hero pointer */
};

/* 11-byte kind entry within a class table (catalog 7). */
struct quaff_kind_entry {
    char bytes[11];
};

extern unsigned char actor_detach_error;
extern unsigned char nd003a;
#define special_shared \
    (*(struct quaff_shared_state far *)QMAJIK_GAME_DATA_BASE)
/* The floor lists at 0x4_0ACA. */
#define special_object_lists \
    (*(struct quaff_item far * far * far *)&actor_detach_error)
/* Per-class kind-table pointers (the class-table region at 0x4_4C67). */
#define quaff_class_tables \
    ((struct quaff_kind_entry far * far *)(&nd003a + 16765U))
/* The fountain's kind entry: the item on the square is a fountain when
   its class and kind resolve here. */
#define fountain_kind_entry \
    (*(struct quaff_kind_entry far *)(&nd003a + 16193U))
extern int menu_list_count;
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define menu_list_count (*(int far *)(&nd005 + 3780))
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern void far *find_record_by_key_8();
extern unsigned int read_key_code(void);
extern int activate_special_object(struct quaff_actor far *actor);
extern int clear_screen_entries(void);
extern struct quaff_item far *notify_matching_items(
    struct quaff_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
extern int random_below(int upper);
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern int total_actor_effect(struct quaff_actor far *actor,
                              int tag, int base);
#endif
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern int place_current_linked_target(struct quaff_actor far *actor);
#endif
extern int unlink_actor_node(struct quaff_actor far *actor,
                             struct quaff_item far *item);
extern int visit_chained_owner_actions(struct quaff_item far *item,
                                       int wanted_tag);
extern int release_pooled_chain(struct quaff_item far *item);
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
#ifndef QMAJIK_MOVE_TRANSLATION_UNIT
extern void copy_text(char far *buffer, char far *text);
extern void append_text(char far *buffer, char far *text);
#endif
#endif
extern char far *format_item_display_name(struct quaff_item far *item);
extern int write_message_line(char far *text);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_C1BBC
#define quaff_confused ((char near *)&nd007 + 910)
#define quaff_fountain_prompt ((char near *)&nd007 + 933)
#define quaff_prefix ((char near *)&nd007 + 960)
#define quaff_twitch ((char near *)&nd007 + 974)
#define quaff_nothing ((char near *)&nd007 + 992)
#define quaff_no_hands ((char near *)&nd007 + 1008)
#else
static char quaff_confused[] = "too confused to quaff!";
static char quaff_fountain_prompt[] = "drink from fountain? (y/n)";
static char quaff_prefix[] = "You drink the";
static char quaff_twitch[] = "your hands twitch";
static char quaff_nothing[] = "Nothing quaffed";
static char quaff_no_hands[] = "You have no hands!";
#endif

/* The q command: quaff. A watched hero is scolded (modes bit 0x4); a
   confused one (kind-0x89 effect) cannot pour. A fountain on the
   square offers a drink first ('y' runs the fountain's special
   action). Otherwise the quaffable carried items (mask 0x2000) are
   listed and the chosen potion's tag-0x41c records -- the drink's
   effects -- are run. A potion drunk from the pack risks a fumble
   (effect 0x41e over the second base stat, times six, against a d100:
   a twitch drops what the hero holds) and is unlinked from the pack;
   the record is freed when its kind-10 quantity runs out, else one
   dose is decremented. Success costs a turn of action credit. */
int action_q(struct quaff_actor far *actor)
{
    struct quaff_item far *item;
    struct quaff_effect far *record;

    if (special_shared.hero == actor &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if (find_record_by_key_8(actor->effects, 0x89) != 0) {
        write_message_line(quaff_confused);
    } else {
        item = special_object_lists[
            special_shared.map[actor->row][actor->column].floor_list];
        while (item != 0) {
            if (quaff_class_tables[item->class] + item->kind ==
                &fountain_kind_entry) {
                write_message_line(quaff_fountain_prompt);
                if (read_key_code() == 'y') {
                    activate_special_object(actor);
                    goto quaff_succeeded;
                }
            }
            item = item->next;
        }

        if (actor->hands != 0) {
            clear_screen_entries();
            item = notify_matching_items(actor, 0x2000, 0);
            if (menu_list_count != 0) {
                if (item != 0) {
                    copy_text(message_buffer, quaff_prefix);
                    append_text(message_buffer,
                                format_item_display_name(item));
                    write_message_line(message_buffer);
                    record = find_record_by_key_8(item->effects, 10);
                    item->row = actor->row;
                    item->column = actor->column;
                    if (record == 0 || record->quantity == 1) {
                        if (actor->hands->right_hand != item &&
                            actor->hands->left_hand != item) {
                            if (random_below(100) >
                                total_actor_effect(
                                    actor, 0x41e,
                                    actor->stats->base_stat_second) * 6) {
                                write_message_line(quaff_twitch);
                                place_current_linked_target(actor);
                            }
                            unlink_actor_node(actor, item);
                        }
                        if (actor->hands->right_hand == item)
                            actor->hands->right_hand = 0;
                        if (actor->hands->left_hand == item)
                            actor->hands->left_hand = 0;
                        visit_chained_owner_actions(item, 0x41c);
                        release_pooled_chain(item);
                    } else {
                        --record->quantity;
                        visit_chained_owner_actions(item, 0x41c);
                    }
quaff_succeeded:
                    actor->stored_moves += actor_minimum_value(actor);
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
