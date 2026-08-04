#include "gstate.h"
/* Monster item-throwing at its quarry, recovered from MAJIK.EXE. */

/* Record header view of the quantity record (kind 10, catalog 8). */
struct thrown_record {
    struct thrown_record far *next;
    struct thrown_record far *previous; /* +0x04 */
    unsigned int kind;          /* +0x08: 10 on a quantity record */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int quantity;               /* +0x12: magnitude - how many are stacked */
};

/* Item record (recomp/NAMING.md item family). */
struct thrown_item {
    struct thrown_item far *next;
    struct thrown_item far *previous;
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
    struct thrown_record far *effects;  /* +0x14: the item's effect chain */
};

/* The first two of the sixteen equipment slots: right hand, left hand. */
struct thrown_slots {
    struct thrown_item far *right_hand; /* +0x00 */
    struct thrown_item far *left_hand;  /* +0x04 */
};

/* Creature record (catalog 3). */
struct throwing_actor {
    struct throwing_actor far *next;        /* +0x00 */
    struct throwing_actor far *previous;    /* +0x04 */
    void far *effects;                      /* +0x08: its effect chain */
    unsigned int flags;                     /* +0x0c */
    unsigned int tag;                       /* +0x0e */
    struct throwing_actor far *target;      /* +0x10: quarry - what it throws at */
    void far *stats;                        /* +0x14 */
    struct thrown_item far *pack;           /* +0x18: pack chain */
    struct thrown_slots far *hands;         /* +0x1c: equipment-slot pointers */
    void far *pending_cast;                 /* +0x20: spell event being cast (actionc.c) */
    int stored_moves;                       /* +0x24: banked turn credit */
    unsigned char variant;                  /* +0x26 */
    unsigned char kind_index;               /* +0x27 */
    unsigned char level;                    /* +0x28 */
    unsigned char armour;                   /* +0x29 */
    unsigned char shield;                   /* +0x2a */
    unsigned char row;                      /* +0x2b */
    unsigned char column;                   /* +0x2c */
};

/* Eleven-byte kind entry from a class table (catalog 7): the variants
   pointer at +0x05 identifies the kind. */
struct thrown_definition {
    char undecoded[5];
    void far *variants;         /* +0x05: the kind's variant table */
    unsigned int rank_flags;    /* +0x09 */
};

/* Game-state block at DS 4057 (catalog 11). */
struct throwing_shared_state {
    char state_before_hero[0x143];      /* game-state head, grid and screen
                                           pointers, clock, events */
    struct throwing_actor far *hero;    /* +0x143: the hero pointer (0x4_06B3) */
};

extern unsigned char nd003a;
extern char far shared_message_buffer[];
/* +0x143: the hero far pointer (0x4_06B3). */
#define throwing_hero \
    (*(struct throwing_actor far * far *) \
         (QMAJIK_GAME_DATA_BASE + 323U))
#define thrown_definition_groups \
    ((struct thrown_definition far * far *) \
         (&nd003a + 16765U))
/* The throwable kind's variant table (nd003a+7206): an item may be
   thrown when its kind entry carries this variants pointer. */
#define throwable_kind_variants (*(char far *)(&nd003a + 7206U))
#define throwing_message_buffer shared_message_buffer

extern int __abs__(int value);
extern int write_message_line(char far *message);
extern char far *describe_related_owner(void far *actor);
extern int visit_chained_owner_actions(void far *owner, int kind);
extern int actor_minimum_value(void far *actor);
extern void far *find_record_by_key_8(void far *records, int kind);
extern int unlink_actor_node(void far *actor, void far *item);
extern void far *clone_object_record(void far *object);
extern void unlink_node(struct thrown_record far *record);
extern int recycle_node_chain(void far *record);
extern int path_reaches_coordinate(void far *actor, int row, int column);
extern int sprintf(char far *destination, char far *format, ...);
extern char far *format_item_display_name(void far *item);
extern int strcat(char far *destination, char far *source);
extern int create_effect406(void far *actor, void far *source, int row, int column);

#ifdef QMAJIK_NATIVE_DATA_C172
#define missing_throw_item_message ((char near *)&nd006 + 2483)
#define throwing_message_format ((char near *)&nd006 + 2487)
#else
static char missing_throw_item_message[] = "mt1";
static char throwing_message_format[] = "the %s throws a";
#endif

/* A monster's throw at its quarry, taken when the quarry is within
   ten rows and columns. The first throwable item (its kind entry
   carries the throwable variants pointer) is taken from the right
   hand, the left hand, then the pack; a held item's tag-0x3eb
   handlers may refuse to let go, wasting the turn. A stack clones one
   off and decrements its quantity record (kind 10). The throw is
   announced when the hero can see the thrower, and create_effect406
   sends the item at the quarry's square. Costs half a move plus one. */
int throw_actor_item(struct throwing_actor far *actor)
{
    struct thrown_record far *record;
    struct thrown_item far *item;
    struct thrown_item far *result;
    char far *name;

    if (__abs__((int)actor->row - actor->target->row) > 10 ||
        __abs__((int)actor->column - actor->target->column) > 10)
        return 0;

    if (actor->hands == 0) {
        write_message_line(missing_throw_item_message);
        write_message_line(describe_related_owner(actor));
        return 0;
    }

    item = actor->hands->right_hand;
    if (item == 0)
        return 0;
    if (thrown_definition_groups[item->item_class][item->kind].variants !=
        &throwable_kind_variants) {
        item = actor->hands->left_hand;
        if (item == 0)
            return 0;
        if (thrown_definition_groups[item->item_class][item->kind].variants !=
            &throwable_kind_variants) {
            item = actor->pack;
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

    if ((actor->hands->right_hand == item &&
         visit_chained_owner_actions(actor->hands->right_hand, 0x3eb) != 0) ||
        (actor->hands->left_hand == item &&
         actor->hands->right_hand != item &&
         visit_chained_owner_actions(actor->hands->left_hand, 0x3eb) != 0)) {
        actor->stored_moves += actor_minimum_value(actor);
        return 1;
    }

    record = find_record_by_key_8(item->effects, 10);
    if (record == 0 || record->quantity == 1) {
        if (actor->hands->right_hand != item &&
            actor->hands->left_hand != item)
            unlink_actor_node(actor, item);

        if (actor->hands->right_hand == item) {
            actor->hands->right_hand = 0;
            if (actor->hands->left_hand == item)
                actor->hands->left_hand = 0;
        }
        if (actor->hands->left_hand == item)
            actor->hands->left_hand = 0;

        item->row = actor->row;
        item->column = actor->column;
        result = item;
    } else {
        --record->quantity;
        result = clone_object_record(item);
        result->row = actor->row;
        result->column = actor->column;
        record = find_record_by_key_8(result->effects, 10);
        if (result->effects == record)
            result->effects = record->next;
        unlink_node(record);
        recycle_node_chain(record);
    }

    if (path_reaches_coordinate(throwing_hero,
                                  actor->row, actor->column) != 0) {
        sprintf(throwing_message_buffer,
                                throwing_message_format,
                                describe_related_owner(actor));
        name = format_item_display_name(result);
        strcat(throwing_message_buffer, name);
        write_message_line(throwing_message_buffer);
    }

    create_effect406(actor, result, actor->target->row,
                      actor->target->column);
    actor->stored_moves += actor_minimum_value(actor) / 2 + 1;
    return 1;
}

#undef throwing_message_buffer
#undef throwable_kind_variants
#undef thrown_definition_groups
#undef throwing_hero
