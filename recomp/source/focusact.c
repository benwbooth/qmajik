#include "gstate.h"
/* Focused-actor random actions recovered from MAJIK.EXE. */

/* Partial creature-record view (recomp/NAMING.md). */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    void far *leader;                   /* +0x0c: who it follows */
    void far *quarry;                   /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats block */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
};

/* Pool-record view of the spawner effect; its magnitude (+0x12) is the
   level the offspring are made at. */
struct source_record {
    void far *next;                     /* +0x00 */
    void far *previous;                 /* +0x04 */
    unsigned int kind;                  /* +0x08: effect kind */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c: attach flags */
    unsigned int tag;                   /* +0x0e: second identifier */
    unsigned int strength;              /* +0x10 */
    int magnitude;                      /* +0x12: spawn level */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.
 */
struct focus_state_record {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[10];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[10];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char undecoded_a[0x28];    /* +0x38: not yet decoded */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char undecoded_b[0x0b];    /* +0x61: not yet decoded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char undecoded_c[0x92];    /* +0x6e: message and glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte squares */
    unsigned char undecoded_d[4];       /* +0x10c: not yet decoded */
    void far *wipe_image;               /* +0x110: saved square image */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char undecoded_e[6];       /* +0x118: not yet decoded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char undecoded_f[7];       /* +0x122: not yet decoded */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char undecoded_g[4];       /* +0x12d: not yet decoded */
    void far *holders;                  /* +0x131: event queue / holder list head */
    struct actor_record far *acting_creature; /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+attribute cell grid */
    void far *creatures_alive;          /* +0x13f: head of the creature chain */
    struct actor_record far *hero;      /* +0x143: the hero */
};

#define focus_state \
    (*(struct focus_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below(int upper);
extern int populate_actors();
extern int remove_actor_effect_chain();
extern int actor_minimum_value();

/* Breeder-effect handler: 17 times in 20 the acting creature spawns one
   more of its own kind, variant, and level beside itself (the first two
   populate_actors arguments pair up into its kind far-pointer slot).  A
   non-hero spawner sheds the effect 13 times in 20, then pays its pace
   cost into its banked moves.  The first two arguments are ignored. */
int apply_random_focus_action(int unused_1, int unused_2,
                              void far *effect)
{
    if (random_below(20) < 4)
        return 0;

    populate_actors(focus_state.acting_creature->kind_index,
                         focus_state.acting_creature->variant,
                         focus_state.acting_creature->level,
                         1,
                         focus_state.acting_creature->row,
                         focus_state.acting_creature->column);
    if (focus_state.acting_creature != focus_state.hero) {
        if (random_below(20) < 14)
            remove_actor_effect_chain(focus_state.acting_creature, effect);
    }
    focus_state.acting_creature->stored_moves +=
        actor_minimum_value(focus_state.acting_creature);
    return 1;
}

/* Spawner-effect handler for kind 3: variant by coin flip, level from
   the effect's magnitude, count taken from the population census (the
   -1), position arguments passed through.  A non-hero spawner sheds the
   effect 4 times in 20 and pays its pace cost. */
int apply_source_focus_action(struct source_record far *source,
                              int row, int column)
{
    register int mode;

    mode = random_below(20) < 11 ? 0 : 1;
    populate_actors(3, mode, source->magnitude, -1,
                         row, column);
    if (focus_state.acting_creature != focus_state.hero &&
        random_below(20) < 5)
        remove_actor_effect_chain(focus_state.acting_creature, source);
    if (focus_state.acting_creature != focus_state.hero)
        focus_state.acting_creature->stored_moves +=
            actor_minimum_value(focus_state.acting_creature);
    return 1;
}
