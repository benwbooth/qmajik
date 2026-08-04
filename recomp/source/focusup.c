#include "gstate.h"
/* Focused-actor update recovered from MAJIK.EXE. */

/* Pool-record view of the effect driving the respawn; its magnitude
   (+0x12) is the level handed to the stocking routine. */
struct update_record {
    void far *next;                     /* +0x00 */
    void far *previous;                 /* +0x04 */
    unsigned int kind;                  /* +0x08: effect kind */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c: attach flags */
    unsigned int tag;                   /* +0x0e: second identifier */
    unsigned int strength;              /* +0x10 */
    int magnitude;                      /* +0x12: spawn level */
};

/* Partial creature-record view: only the banked moves at +0x24. */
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
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.
 */
struct shared_actor_state {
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

#define shared_actor_state \
    (*(struct shared_actor_state far *)QMAJIK_GAME_DATA_BASE)
#ifndef QMAJIK_ACTOR_TRANSLATION_UNIT
/* Maps onto populate_actors' argument slots: kind and variant pair up
   into its kind far-pointer parameter, count -1 takes the census path. */
extern void apply_update_values(int kind, int variant, int level,
                                int count, int row, int column);
#endif
extern int actor_minimum_value();
extern int random_below(int limit);
extern int remove_actor_effect_chain();

/* Respawn-effect handler: stocks kind-2 creatures at the effect's
   magnitude level, count taken from the population census.  A non-hero
   bearer pays its pace cost into its banked moves and sheds the effect
   4 times in 20. */
int update_focused_actor(struct update_record far *record,
                         int row, int column)
{
    apply_update_values(2, -1, record->magnitude, -1, row, column);
    if (shared_actor_state.acting_creature != shared_actor_state.hero) {
        shared_actor_state.acting_creature->stored_moves +=
            actor_minimum_value(shared_actor_state.acting_creature);
        if (random_below(0x14) < 5)
            remove_actor_effect_chain(shared_actor_state.acting_creature,
                                      record);
    }
    return 1;
}
