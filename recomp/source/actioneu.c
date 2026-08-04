#include "gstate.h"
/* Uppercase-E eat action recovered from MAJIK.EXE. */

/* Record header view of the quantity record (kind 10, catalog 8). */
struct eat_record {
    struct eat_record far *next;
    struct eat_record far *previous;
    unsigned int kind;          /* +0x08: 10 on a quantity record */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int quantity;               /* +0x12: magnitude - how many are stacked */
};

/* Item record (recomp/NAMING.md item family). */
struct eat_item {
    struct eat_item far *next;
    struct eat_item far *previous;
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
    struct eat_record far *effects; /* +0x14: the item's effect chain */
};

/* The first three of the sixteen equipment slots; the captions at
   nd005+0x12da name the hands, and actionb.c reads +0x08 as the
   shield. */
struct eat_hands {
    struct eat_item far *right_hand;    /* +0x00 */
    struct eat_item far *left_hand;     /* +0x04 */
    struct eat_item far *shield;        /* +0x08 */
};

/* Creature record (catalog 3). */
struct eat_actor {
    struct eat_actor far *next;         /* +0x00 */
    struct eat_actor far *previous;     /* +0x04 */
    void far *effects;                  /* +0x08: its effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10 */
    void far *stats;                    /* +0x14 */
    struct eat_item far *pack;          /* +0x18: pack chain */
    struct eat_hands far *hands;        /* +0x1c: equipment-slot pointers */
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
    unsigned char modes;                /* +0x30: bit 4 blocks deliberate actions */
};

/* Game-state block at DS 4057 (catalog 11). */
struct eat_current_actor_state {
    char state_before_hero[0x143];      /* game-state head, grid and screen
                                           pointers, clock, events */
    struct eat_actor far *hero;         /* +0x143: the hero pointer (0x4_06B3) */
};

extern char far shared_message_buffer[];
#define current_actor_record \
    (*(struct eat_current_actor_state far *)QMAJIK_GAME_DATA_BASE)
extern char far *action_blocked_message;
extern unsigned char far nd005;
#define action_blocked_message (*(char far * far *)(&nd005 + 20))
#define message_buffer shared_message_buffer
extern int clear_screen_entries(void);
extern struct eat_item far *notify_matching_items(
    struct eat_actor far *actor, unsigned int primary_mask,
    unsigned int secondary_mask);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern void far *find_record_by_key_8(void far *records, int kind);
#endif
extern int unlink_actor_node(void far *actor, void far *item);
extern int visit_action_nodes(void far *records, int kind, void far *owner);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int strcpy(char far *destination, char far *source);
extern int strcat(char far *destination, char far *source);
extern char far *format_item_display_name(void far *item);
#endif
extern int write_message_line(char far *message);
extern int release_pooled_chain(struct eat_item far *item);
#ifndef QMAJIK_ACTION2_TRANSLATION_UNIT
extern int actor_minimum_value(void far *actor);
#endif

#ifdef QMAJIK_NATIVE_DATA_C172
#define eat_prefix ((char near *)&nd006 + 895)
#define eat_no_hands ((char near *)&nd006 + 907)
#else
static char eat_prefix[] = "you eat the";
static char eat_no_hands[] = "you have no hands!";
#endif

/* The 'E' command: eat something edible (descriptor-category mask
   0x4000) from the hands or pack. A stack decrements its quantity
   record (kind 10); a single item leaves the hand or pack and its
   whole chain is released. Either way the item's 0x3ff and 0x41c
   handlers run and one move is charged. */
int action_e_upper(struct eat_actor far *actor)
{
    struct eat_item far *item;
    struct eat_record far *record;

    if (current_actor_record.hero == actor &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
    } else if (actor->hands != 0) {
        clear_screen_entries();
        item = notify_matching_items(actor, 0x4000, 0);
        if (item != 0) {
            record = find_record_by_key_8(item->effects, 10);
            if (record == 0 || record->quantity == 1) {
                if (actor->hands->right_hand != item &&
                    actor->hands->left_hand != item) {
                    unlink_actor_node(actor, item);
                    item->row = actor->row;
                    item->column = actor->column;
                }
                if (actor->hands->right_hand == item)
                    actor->hands->right_hand = 0;
                if (actor->hands->left_hand == item)
                    actor->hands->left_hand = 0;
                visit_action_nodes(item->effects, 0x3ff, item);
                visit_action_nodes(item->effects, 0x41c, item);
                strcpy(message_buffer, eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
                release_pooled_chain(item);
            } else {
                --record->quantity;
                visit_action_nodes(item->effects, 0x3ff, item);
                visit_action_nodes(item->effects, 0x41c, item);
                strcpy(message_buffer, eat_prefix);
                strcat(message_buffer,
                            format_item_display_name(item));
                write_message_line(message_buffer);
            }
            actor->stored_moves += actor_minimum_value(actor);
            return 1;
        }
    } else {
        write_message_line(eat_no_hands);
    }
    return 0;
}

#undef action_blocked_message
#undef message_buffer
#undef current_actor_record
