#include "gstate.h"
/* Actor touch-action setup recovered from MAJIK.EXE. */

/* Stats-block view (catalog 4); only the fourth base stat is read. */
struct actor_status {
    unsigned char stat_copy[6];           /* +0x00 working copies of the six stats */
    unsigned char stat_base[3];           /* +0x06 the first three base stats */
    unsigned char fourth_stat_base;       /* +0x09 fourth base stat; feeds the strength formula */
};

/* Creature-record view (catalog 3); the acting creature. */
struct actor_record {
    struct actor_record far *next;        /* +0x00 chain link */
    struct actor_record far *previous;    /* +0x04 backward link */
    void far *effects;                    /* +0x08 the creature's effect chain */
    void far *owner;                      /* +0x0c */
    void far *quarry;                     /* +0x10 what it has fixed on */
    struct actor_status far *stats;       /* +0x14 28-byte stats/kind block */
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

/* Pool-record header view (catalog 1); the touch action record. */
struct target_record {
    struct target_record far *next;       /* +0x00 chain link */
    struct target_record far *previous;   /* +0x04 backward link */
    unsigned int kind;                    /* +0x08 kind word; low bits index the variant table */
};

/* Master variant-table entry, 33 bytes (image 0x4CA50; catalog 7);
   only the travelling glyph is read here. */
struct target_kind_record {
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

/* Game-state block view (DGROUP, flat 0x40570; catalog 11). */
struct shared_actor_state_record {
    char game_state_head[0x135];          /* view metrics, tables, queues — unread here */
    void far *acting_creature;            /* +0x135 creature whose turn is being taken */
    int message_line;                     /* +0x139 which message line is next */
    void far *screen_cells;               /* +0x13b screen/terrain grid pointer */
    void far *creature_list;              /* +0x13f head of the creature chain */
    struct actor_record far *hero;        /* +0x143 the hero pointer */
};

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#include "typeview.h"
#define target_kinds ((struct target_kind_record near *)QMAJIK_TYPE_BYTES)
#else
struct target_kind_record target_kinds[1];
#endif
#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int resolve_record_position();
extern int total_actor_effect();
extern int actor_minimum_value();
extern int write_message_line(char far *message);
extern int trace_grid_effect();

#ifdef QMAJIK_TYPEDATA_EXTERNAL
#define aborted_message ((char near *)9713)
#else
char aborted_message[] = "aborted";
#endif

/* Begin a touch action: resolve the target square, then trace the grid
   effect from the actor's square toward it with strength 10 * effect-
   adjusted stat + 5 * level (at least 10), drawing the variant's glyph
   and ignoring blocking terrain.  A non-hero actor that is still there
   banks the action's cost and reports 1. */
int begin_actor_touch(struct actor_record far *actor,
                      struct target_record far *target)
{
    unsigned destination_column;
    unsigned actor_row;
    unsigned actor_column;
    unsigned far *row_pointer;
    unsigned far *column_pointer;
    int adjusted_stat;
    unsigned position[2];
    unsigned char glyph;
    int result;
    register int strength;
    register unsigned destination_row;

    position[0] = 0;
    position[1] = 0;
    row_pointer = &position[0];
    column_pointer = &position[1];
    if (resolve_record_position(actor, row_pointer, column_pointer) == 0) {
        if (shared_actor_state.hero == actor)
            write_message_line(aborted_message);
        return 0;
    }

    adjusted_stat = total_actor_effect(actor, 0x41b,
                                       actor->stats->fourth_stat_base);
    strength = adjusted_stat * 10 + (unsigned)actor->level * 5;
    strength = strength < 10 ? 10 : strength;

    glyph = target_kinds[target->kind & 0x7fff].glyph;
    actor_row = actor->row;
    destination_row = *row_pointer;
    actor_column = actor->column;
    destination_column = *column_pointer;
    *row_pointer = actor_row;
    *column_pointer = actor_column;
    result = trace_grid_effect(target, row_pointer, column_pointer,
                               destination_row, destination_column, strength,
                               glyph, 1);

    if ((actor->state_flags & 0x80) == 0 &&
        shared_actor_state.hero != actor) {
        actor->stored_moves += actor_minimum_value(actor);
        return 1;
    }
    return result;
}
