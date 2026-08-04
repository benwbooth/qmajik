#include "gstate.h"
/* Effective creature pace recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block, down to the pace trait
 * byte at +0x19 (recomp/NAMING-catalog.md section 4).
 */
struct actor_status {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
    unsigned char morale;               /* +0x12 */
    unsigned char mana;                 /* +0x13 */
    long experience;                    /* +0x14 */
    unsigned char pace_now;             /* +0x18: working pace */
    unsigned char pace;                 /* +0x19: the kind's pace trait */
};

/* Partial creature-record view: only the stats pointer at +0x14 is read. */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct actor_status far *stats;     /* +0x14: the stats block above */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct pace_shared_state {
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

#define pace_shared \
    (*(struct pace_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int total_actor_effect();

/* How far something moves in a turn (lockstep-verified as pace_after_effects,
   MAJIK+0x2DF97): the kind's pace trait adjusted by every kind-0x418 pace
   effect, never below 1 -- or below 2 for the hero, who is never slowed to
   a crawl the way anything else can be. */
int actor_minimum_value(struct actor_record far *actor)
{
    register int value;

    value = actor->stats->pace;
    value = total_actor_effect(actor, 0x418, value);
    if (pace_shared.current_actor == actor && value < 2)
        return 2;
    if (value <= 0)
        return 1;
    return value;
}
