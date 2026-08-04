#include "gstate.h"
/* Actor-selected action execution recovered from MAJIK.EXE. */

/* Stats-block view (catalog 4); only the fourth base stat is read. */
struct action_auxiliary {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char stat_base[3];           /* +0x06 the first three base stats */
    unsigned char fourth_stat_base;       /* +0x09 fourth base stat; feeds the strength formula */
};

/* Creature-record view (catalog 3); the acting creature. */
struct action_actor {
    struct action_actor far *next;        /* +0x00 chain link */
    struct action_actor far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    struct action_auxiliary far *auxiliary; /* +0x14 28-byte stats/kind block */
    void far *spare_pointer_a;            /* +0x18 cleared on reuse; no reader recovered */
    void far *slots;                      /* +0x1c sixteen equipment-slot pointers */
    void far *spare_pointer_b;            /* +0x20 cleared on reuse; no reader recovered */
    int stored_moves;                     /* +0x24 action cost banked instead of acting */
    unsigned char variant;                /* +0x26 variant template it was made from */
    unsigned char kind_index;             /* +0x27 creature-kind index */
    unsigned char level;                  /* +0x28 */
    unsigned char armour;                 /* +0x29 */
    unsigned char shield;                 /* +0x2a */
    unsigned char row;                    /* +0x2b the square it stands on */
    unsigned char column;                 /* +0x2c */
};

/* Effect-record view (catalog 1); one record of the action chain, its
   magnitude word holding the amount. */
struct action_item {
    struct action_item far *next;         /* +0x00 chain link */
    struct action_item far *previous;     /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low bits index the variant table */
    unsigned int handler;                 /* +0x0a handler table index */
    unsigned int flags;                   /* +0x0c attach flags; bit 1 chains the run on */
    unsigned int tag;                     /* +0x0e second identifier */
    unsigned int strength;                /* +0x10 */
    int amount;                           /* +0x12 magnitude word */
};

/* Head of the master variant-table entry (33 bytes, image 0x4CA50;
   catalog 7); the divisor and the travelling glyph are read here. */
struct action_definition {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales the amount into a radius */
    unsigned char glyph;                  /* +0x04 glyph drawn while the effect travels */
    char far *name;                       /* +0x05 the variant's display name */
    unsigned int flags;                   /* +0x09 flag word */
    unsigned int strength;                /* +0x0b master strength word */
    int handler;                          /* +0x0d handler-table index (table at 0x4E121) */
    int on_lying_handler;                 /* +0x0f handler run on what lies at the square */
    int on_creature_handler;              /* +0x11 handler run on the creature at the square */
    int always_handler;                   /* +0x13 handler always run for the square */
    int effect_kind;                      /* +0x15 kind of the per-square record a spread updates */
    unsigned int clear_mask;              /* +0x17 expiry clear mask */
    char before_gone_text[2];             /* +0x19 no reader recovered */
    char far *gone_text;                  /* +0x1b expiry message */
    char entry_tail[2];                   /* +0x1f no reader recovered */
};

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define action_definitions ((struct action_definition near *)QMAJIK_TYPE_BYTES)
#define action_aborted_message ((char near *)9713)
#else
struct action_definition action_definitions[128] = { { { 0 }, 1, 0 } };
static char action_aborted_message[] = "aborted";
#endif

/* The shared "where the action landed" words at type bytes
   +6625/+6627. */
#ifdef QMAJIK_TYPEDATA_INTERNAL
#define action_destination_row (*(int near *)6625)
#define action_destination_column (*(int near *)6627)
#else
int action_destination_row;
int action_destination_column;
#endif

/* The hero pointer at game-state +0x143 (catalog 11). */
#define action_focus_actor \
    (*(struct action_actor far * near *)(QMAJIK_GAME_DATA_BASE + 323U))
extern int resolve_record_position();
extern int total_actor_effect();
extern int walk_visible_coordinate_line();
#ifdef QMAJIK_EFFECT_TRANSLATION_UNIT
#define apply_action_item apply_bounded_area
#else
extern void apply_action_item(struct action_item far *item, int amount,
                              int row, int column);
#endif
extern int actor_minimum_value();
extern int write_message_line(char far *message);

/* Execute a selected action: resolve the target square, walk the
   visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), park the reached square in the shared
   destination words, then apply each record of the action chain there
   (amount over its variant's divisor) while flag bit 1 chains the run
   on.  A non-hero actor banks the action's cost. */
int execute_selected_action(struct action_actor far *actor,
                            struct action_item far *item)
{
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int item_amount;
    int walk_row;
    int walk_column;
    unsigned char glyph;
    register int strength;
    register int actor_row;

    walk_row = 0;
    walk_column = 0;
    row_address = &walk_row;
    column_address = &walk_column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (action_focus_actor == actor)
            write_message_line(action_aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(
        actor, 0x41b, actor->auxiliary->fourth_stat_base);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph =
        action_definitions[item->definition & 0x7fff].glyph;

    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (action_focus_actor != actor) {
        if (walk_visible_coordinate_line(
                row_address, column_address,
                destination_row, destination_column, strength,
                glyph, 0) == 0)
            return 0;
    } else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    action_destination_row = actor_row;
    action_destination_column = actor_column;
    while (item != 0) {
        item_amount =
            item->amount /
            action_definitions[item->definition & 0x7fff].amount_divisor;
        apply_action_item(item, item_amount, actor_row, actor_column);
        if ((item->flags & 2) == 0)
            break;
        item = item->next;
    }

    if (action_focus_actor != actor)
        actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
