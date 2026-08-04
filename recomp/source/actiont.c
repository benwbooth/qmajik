#include "gstate.h"
/* T throw-item action recovered from MAJIK.EXE. */

/* Partial view of a pool record: the kind-10 quantity effect keeps its
   count in the magnitude word at +0x12. */
struct throw_record {
    struct throw_record far *next;
    struct throw_record far *previous;
    unsigned int kind;          /* +0x08: record kind, the find-by-kind key */
    unsigned int handler;       /* +0x0a */
    unsigned int flags;         /* +0x0c */
    unsigned int tag;           /* +0x0e */
    unsigned int strength;      /* +0x10 */
    int amount;                 /* +0x12: magnitude -- the quantity carried */
};

/* Item record (recomp/NAMING.md item family). */
struct throw_item {
    struct throw_item far *next;
    struct throw_item far *previous;
    unsigned int level;         /* +0x08 */
    unsigned char quality;      /* +0x0a */
    unsigned char appearance;   /* +0x0b */
    unsigned char grade;        /* +0x0c */
    unsigned char row;
    unsigned char column;
    unsigned char variant;      /* +0x0f */
    unsigned int flags;         /* +0x10 */
    unsigned char kind;         /* +0x12 */
    unsigned char item_class;   /* +0x13 */
    struct throw_record far *effects;   /* +0x14: the item's effect chain */
};

/* The first two of the sixteen equipment slots; the captions at
   nd005+0x12da name them right hand and left hand. */
struct throw_hands {
    struct throw_item far *right_hand;
    struct throw_item far *left_hand;
};

/* Head of the 28-byte stats block; the fumble check totals effect 0x41e
   over the second base stat (not pinned to a named attribute). */
struct throw_stats {
    unsigned char stat_copy[6];
    unsigned char base_stat_first;
    unsigned char base_stat_second;
};

/* Partial view of a creature record (recomp/NAMING.md). */
struct throw_actor {
    struct throw_actor far *next;
    struct throw_actor far *previous;
    void far *effects;          /* +0x08: the creature's own effect chain */
    void far *active_state;     /* +0x0c: header flags/tag words */
    void far *quarry;           /* +0x10 */
    struct throw_stats far *stats;      /* +0x14 */
    void far *pack;             /* +0x18: carried-inventory chain */
    struct throw_hands far *hands;      /* +0x1c: equipment-slot pointers */
    unsigned char spare_bytes[4];       /* +0x20: cleared on reuse; no recovered reader */
    int action_count;           /* +0x24: turn credit spent by acting */
    unsigned char variant;      /* +0x26 */
    unsigned char kind_index;   /* +0x27 */
    unsigned char level;        /* +0x28 */
    unsigned char armour;       /* +0x29 */
    unsigned char shield;       /* +0x2a */
    unsigned char row;
    unsigned char column;
    unsigned char state_flags;  /* +0x2d */
    unsigned char glyph;        /* +0x2e */
    unsigned char temperament;  /* +0x2f */
    unsigned char modes;        /* +0x30: 0x4 blocked by the shopkeeper */
};

/* View of the game-state block: only the hero pointer at +0x143 is read. */
struct throw_shared_state {
    unsigned char state_before_hero[0x143];
    struct throw_actor far *hero;       /* +0x143 (0x4_06B3): the hero pointer */
};

#define special_shared \
    (*(struct throw_shared_state far *)QMAJIK_GAME_DATA_BASE)
#ifdef QMAJIK_NATIVE_DATA_MENU
#define action_blocked_message \
    (*(char far * near *)((unsigned char near *)&nd005 + 20))
#else
char far *action_blocked_message;
#endif

extern void far *notify_matching_items();
extern int resolve_record_position();
extern int visit_chained_owner_actions();
extern void far *find_record_by_key_8();
extern int random_below(int upper);
extern int total_actor_effect();
extern int place_current_linked_target();
extern int unlink_actor_node();
extern void far *clone_object_record();
extern int unlink_node();
extern int recycle_node_chain();
extern int write_message_line(char far *message);
extern int visit_chained_owner_actions();
extern int create_effect406(struct throw_actor far *actor,
                             struct throw_item far *item,
                             int row, int column);
extern int refresh_actor_view_edges(struct throw_actor far *actor);
extern int actor_minimum_value();

#ifdef QMAJIK_NATIVE_DATA_MENU
#define throw_aborted ((char near *)&nd005 + 5460)
#define throw_twitch ((char near *)&nd005 + 5474)
#define throw_succeeded ((char near *)&nd005 + 5492)
#define throw_nothing ((char near *)&nd005 + 5502)
#define throw_no_hands ((char near *)&nd005 + 5518)
#else
static char throw_aborted[] = "throw aborted";
static char throw_twitch[] = "your hands twitch";
static char throw_succeeded[] = "nice toss";
static char throw_nothing[] = "Nothing thrown.";
static char throw_no_hands[] = "You have no hands!";
#endif

/* t command: pick an item and a target square, split one off a stack
   when needed, then hand the flight to create_effect406. Tag 0x3eb lets
   a held item refuse to leave the hand; 0x3ee runs its departure. */
int action_t(struct throw_actor far *actor)
{
    struct throw_item far *item;
    struct throw_item far *thrown;
    struct throw_record far *quantity;
    unsigned int far *row_pointer;
    unsigned int far *column_pointer;
    unsigned int row;
    unsigned int column;

    if (actor == special_shared.hero &&
        (actor->modes & 4) != 0) {
        write_message_line(action_blocked_message);
        goto failed;
    }

    row = actor->row;
    column = actor->column;
    row_pointer = &row;
    column_pointer = &column;
    if (actor->hands == 0)
        goto no_hands;

    item = notify_matching_items(actor, 0, 0);
    if (item == 0)
        goto nothing_thrown;
    if (resolve_record_position(actor, row_pointer,
                                column_pointer) == 0) {
        write_message_line(throw_aborted);
        goto failed;
    }

    if ((actor->hands->right_hand == item &&
         visit_chained_owner_actions(actor->hands->right_hand,
                                     0x3eb) != 0) ||
        (actor->hands->left_hand == item &&
         actor->hands->right_hand != item &&
         visit_chained_owner_actions(actor->hands->left_hand,
                                     0x3eb) != 0)) {
        actor->action_count += actor_minimum_value(actor);
        goto succeeded;
    }

    quantity = find_record_by_key_8(item->effects, 10);
    if (quantity == 0 || quantity->amount == 1) {
        if (actor->hands->right_hand != item &&
            actor->hands->left_hand != item) {
            /* Fumble roll: d100 against six times the effect-0x41e
               total over the second base stat. */
            if (random_below(100) >
                total_actor_effect(actor, 0x41e,
                                   actor->stats->base_stat_second) * 6) {
                write_message_line(throw_twitch);
                place_current_linked_target(actor);
            }
            unlink_actor_node(actor, item);
        }
        if (actor->hands->right_hand == item) {
            actor->hands->right_hand = 0;
            if (actor->hands->left_hand == item)
                actor->hands->left_hand = 0;
        }
        if (actor->hands->left_hand == item)
            actor->hands->left_hand = 0;

        item->row = actor->row;
        item->column = actor->column;
        thrown = item;
    } else {
        --quantity->amount;
        thrown = clone_object_record(item);
        thrown->row = actor->row;
        thrown->column = actor->column;
        quantity = find_record_by_key_8(thrown->effects, 10);
        if (thrown->effects == quantity)
            thrown->effects = quantity->next;
        unlink_node(quantity);
        recycle_node_chain(quantity);
    }

    write_message_line(throw_succeeded);
    visit_chained_owner_actions(item, 0x3ee);
    create_effect406(actor, thrown, *row_pointer, *column_pointer);
    refresh_actor_view_edges(actor);
    actor->action_count += actor_minimum_value(actor) / 2 + 1;

succeeded:
    return 1;

nothing_thrown:
    write_message_line(throw_nothing);
    goto failed;

no_hands:
    write_message_line(throw_no_hands);

failed:
    return 0;
}

#ifdef QMAJIK_NATIVE_DATA_MENU
#undef throw_no_hands
#undef throw_nothing
#undef throw_succeeded
#undef throw_twitch
#undef throw_aborted
#undef action_blocked_message
#endif

#undef special_shared
