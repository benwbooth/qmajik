#include "gstate.h"
/* Cold-drain effect tick recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block (recomp/NAMING.md);
 * only the current hit points at +0x10 are touched here.
 */
struct actor_resource {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
};

/*
 * Partial creature-record view (49 bytes; recomp/NAMING.md).  The tick
 * reads the stats pointer and the state flags.
 */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct actor_resource far *stats;   /* +0x14: the stats block above */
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
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there */
};

/* Partial pool-record view of the drain effect itself. */
struct drain_effect {
    struct drain_effect far *next;      /* +0x00 */
    struct drain_effect far *previous;  /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: how hard the cold bites */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct shared_actor_state_record {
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
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+flag cell grid, 50 per row */
    int creatures_alive;                /* +0x13f */
    unsigned char undecoded_h[2];       /* +0x141: not yet decoded */
    struct actor_record far *current_actor; /* +0x143: the hero */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int random_below();
extern int write_message_line();
extern int remove_actor_effect_chain();
extern int count_effect_amount();
extern void far * destroy_actor();

char drain_start_message[] = "you are frostbitten!";
char drain_continue_message[] = "you are freezing";

/* One tick of the cold drain: on a random_below(10) >= 6 roll the effect
   loses a quarter of its magnitude plus one; spent (<= 2) it is removed,
   otherwise the remainder comes out of the victim's hit points after the
   kind-0x41 resistance total (tripled for anything that is not the hero,
   capped at 90%).  Answers 1 when the bearer was already gone or dies. */
int apply_actor_resource_drain(struct actor_record far *actor,
                               struct drain_effect far *effect)
{
    register int amount;
    register int resistance;

    if ((actor->state_flags & 0x80) != 0)
        return 1;
    if (effect->flags != 0x80 && random_below(10) >= 6) {
        if (shared_actor_state.current_actor == actor)
            write_message_line(drain_start_message);

        amount = effect->magnitude - effect->magnitude / 4 - 1;
        if (amount <= 2) {
            remove_actor_effect_chain(actor, effect);
        } else {
            effect->magnitude = amount;
            if (shared_actor_state.current_actor == actor &&
                random_below(10) < 4)
                write_message_line(drain_continue_message);

            /* kind 0x41: the cold-resistance effect total */
            resistance = count_effect_amount(actor, 0x41);
            if (shared_actor_state.current_actor != actor)
                resistance *= 3;
            resistance = resistance > 90 ? 90 : resistance;
            amount -= amount * resistance / 100;
            amount = amount < 0 ? 0 : amount;
            actor->stats->hit_points -= amount;
            if (actor->stats->hit_points < 0) {
                destroy_actor(actor);
                return 1;
            }
        }
    }
    return 0;
}
