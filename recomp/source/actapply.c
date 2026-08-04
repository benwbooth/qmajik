#include "gstate.h"
/* Definition-dispatched actor action application recovered from MAJIK.EXE. */

/* Stats-block view (catalog 4); only the fourth base stat is read. */
struct apply_stats {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char stat_base[3];           /* +0x06 the first three base stats */
    unsigned char fourth_stat_base;       /* +0x09 fourth base stat; feeds the strength formula */
};

/* Creature-record view (catalog 3); the acting creature. */
struct apply_actor {
    struct apply_actor far *next;         /* +0x00 chain link */
    struct apply_actor far *previous;     /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    struct apply_stats far *stats;        /* +0x14 28-byte stats/kind block */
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
    unsigned char state_flags;            /* +0x2d state bits; 0x80 = no longer there */
};

/* Pool-record header view (catalog 1); the action being applied. */
struct apply_action {
    struct apply_action far *next;        /* +0x00 chain link */
    struct apply_action far *previous;    /* +0x04 backward link */
    unsigned int definition;              /* +0x08 kind word; low bits index the variant table */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7). */
struct apply_definition {
    unsigned char before_divisor[3];      /* +0x00 small constants; no reader recovered here */
    unsigned char amount_divisor;         /* +0x03 scales a record's magnitude down */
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

/* Eight-byte grid entry (catalog 9). */
struct apply_cell {
    unsigned int object_group;            /* +0x00 indexes the floor/owner list table at 0x40ACA */
    unsigned int actor_group;             /* +0x02 indexes the creature list table at 0x40ACE */
    unsigned int record_group;            /* +0x04 indexes the record list table at 0x40AD2 */
    int terrain;                          /* +0x06 the position's kind word */
};

typedef struct apply_cell apply_row[50];

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct apply_shared_state {
    char before_map[0x108];               /* leading state words — unread here */
    apply_row far *map;                   /* +0x108 the grid pointer */
    char before_hero[0x37];               /* images, view corners, clock, queues — unread here */
    struct apply_actor far *hero;         /* +0x143 the hero pointer */
};

typedef int (far *apply_handler)();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define apply_definitions ((struct apply_definition near *)QMAJIK_TYPE_BYTES)
#define apply_handlers ((apply_handler near *)(QMAJIK_TYPE_BYTES + 5841))
#else
struct apply_definition apply_definitions[177];
apply_handler apply_handlers[1];
#endif

extern struct apply_shared_state apply_shared;
extern unsigned long far *apply_object_groups;
extern unsigned long far *apply_actor_groups;
extern unsigned char actor_detach_error;
#define apply_shared \
    (*(struct apply_shared_state far *)QMAJIK_GAME_DATA_BASE)
#define apply_object_groups \
    (*(unsigned long far * near *)&actor_detach_error)
#define apply_actor_groups \
    (*(unsigned long far * near *)(&actor_detach_error + 4U))
extern int resolve_record_position();
extern int write_message_line(char far *message);
extern int total_actor_effect();
extern int walk_visible_coordinate_line();
extern int actor_minimum_value();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#define unavailable_apply_message ((char near *)9713)
#else
static char unavailable_apply_message[] = "action unavailable";
#endif

/* Apply a definition-dispatched action: resolve the target square, walk
   the visible line toward it with strength 10 * effect-adjusted stat
   + 5 * level (at least 10), then run the definition's on-creature,
   on-lying, and always handlers at the square reached.  A non-hero
   actor that is still there banks the action's cost and reports 1. */
int apply_actor_action(struct apply_actor far *actor,
                       struct apply_action far *action)
{
    unsigned long lying_record;
    unsigned long creature_record;
    int destination_row;
    int destination_column;
    int actor_column;
    int far *row_address;
    int far *column_address;
    int adjusted_stat;
    int strength;
    int row;
    int column;
    int glyph;
    int result;
    register unsigned int definition;
    register int actor_row;

    row = 0;
    column = 0;
    row_address = &row;
    column_address = &column;
    if (resolve_record_position(actor, row_address, column_address) == 0) {
        if (apply_shared.hero == actor)
            write_message_line(unavailable_apply_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, 0x41b,
                                       actor->stats->fourth_stat_base);
    strength = adjusted_stat * 10 + actor->level * 5;
    strength = strength < 10 ? 10 : strength;
    glyph = apply_definitions[action->definition & 0x7fff].glyph;
    definition = action->definition & 0x7fff;
    actor_row = actor->row;
    destination_row = *row_address;
    actor_column = actor->column;
    destination_column = *column_address;
    *row_address = actor_row;
    *column_address = actor_column;

    if (apply_shared.hero != actor) {
        if (walk_visible_coordinate_line(row_address, column_address,
                                         destination_row, destination_column,
                                         strength, glyph, 0) == 0)
            return 0;
    }
    else {
        walk_visible_coordinate_line(row_address, column_address,
                                     destination_row, destination_column,
                                     strength, glyph, 0);
    }

    actor_row = *row_address;
    actor_column = *column_address;
    result = 0;
    if (apply_definitions[definition].on_creature_handler != 0) {
        if ((creature_record = apply_actor_groups[
                 apply_shared.map[actor_row][actor_column].actor_group]) != 0)
            result = apply_handlers[
                apply_definitions[definition].on_creature_handler](
                    creature_record, action);
    }
    if (apply_definitions[definition].on_lying_handler != 0) {
        if ((lying_record = apply_object_groups[
                 apply_shared.map[actor_row][actor_column].object_group]) != 0)
            result = apply_handlers[
                apply_definitions[definition].on_lying_handler](
                    lying_record, action);
    }
    if (apply_definitions[definition].always_handler != 0)
        result = apply_handlers[
            apply_definitions[definition].always_handler](
                action, actor_row, actor_column);

    if ((actor->state_flags & 0x80) == 0 &&
        apply_shared.hero != actor) {
        actor->stored_moves += actor_minimum_value(actor);
        return 1;
    }
    return result;
}
