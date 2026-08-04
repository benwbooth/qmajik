#include "gstate.h"
/* Stun-recovery tick recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block: the third of the six
 * base stats (+0x08) is the stay-down roll's base.
 */
struct actor_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char first_base_stat;      /* +0x06 */
    unsigned char second_base_stat;     /* +0x07 */
    unsigned char third_base_stat;      /* +0x08: base of the recovery roll below */
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
struct actor_record {
    struct actor_record far *next;      /* +0x00 */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct actor_stats far *stats;      /* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit; the tick's cost lands here */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: bit 4 = mid-spellcast */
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
extern int write_message_line();
extern int random_below();
extern int total_actor_effect();
extern int place_current_linked_target();
extern void far * find_record_by_key_8();
extern long find_visible_actor();
extern int remove_actor_effect_chain();
extern int select_record_mode();
extern int refresh_actor_view_edges();
extern int actor_minimum_value();

static char still_stunned_message[] = "you are still stunned!";
static char player_revives_message[] = "you revive!";
static char actor_revives_message[] = "it revives!";

/* One tick while stunned: a roll over the third base stat (adjusted by
   tag-0x461 effects through total_actor_effect) retargets the victim
   (place_current_linked_target); a bearer of a kind-0x7e effect then has
   a chance to revive -- announced to whoever can see it -- removing this
   effect.  Any spellcast drops back to mode 1, a stunned hero has the
   view edges refreshed, and the tick's pace lands in the stored moves.
   Always answers 1: the turn is spent. */
int update_actor_revival(struct actor_record far *actor, void far *effect)
{
    if (shared_actor_state.current_actor == actor)
        write_message_line(still_stunned_message);

    if (random_below(100) >
        total_actor_effect(actor, 0x461, actor->stats->third_base_stat))
        place_current_linked_target(actor);

    /* kind 0x7e: only its bearers may revive here */
    if (find_record_by_key_8(actor->effects, 0x7e) != 0 &&
        random_below(10) < 6) {
        if (shared_actor_state.current_actor == actor)
            write_message_line(player_revives_message);
        else if (find_visible_actor(shared_actor_state.current_actor->row,
                                    shared_actor_state.current_actor->column,
                                    actor->row, actor->column) != 0)
            write_message_line(actor_revives_message);
        remove_actor_effect_chain(actor, effect);
    }

    if ((actor->state_flags & 4) != 0)
        select_record_mode(actor, 1);
    if (shared_actor_state.current_actor == actor)
        refresh_actor_view_edges(actor);
    actor->stored_moves += actor_minimum_value(actor);
    return 1;
}
