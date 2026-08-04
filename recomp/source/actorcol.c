#include "gstate.h"
/* Creature-on-creature mid-flight collision recovered from MAJIK.EXE. */

/* Bare record-header view; only the chain is walked (find-by-kind). */
struct collision_record {
    struct collision_record far *next;      /* +0x00 */
    struct collision_record far *previous;  /* +0x04 */
};

/*
 * Partial view of the 28-byte creature stats block; only the current hit
 * points at +0x10 are touched here.
 */
struct collision_statistics {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
struct collision_actor {
    struct collision_actor far *next;       /* +0x00 */
    struct collision_actor far *previous;   /* +0x04 */
    struct collision_record far *effects;   /* +0x08: the creature's own effect chain */
    struct collision_actor far *link;       /* +0x0c: the header's flags/tag words read
                                               as one far pointer; only tested for null */
    void far *quarry;                        /* +0x10: what it has fixed on */
    struct collision_statistics far *stats;  /* +0x14: the stats block above */
    void far *inventory;                     /* +0x18: pack chain */
    void far *equipment_slots;               /* +0x1c: sixteen slot pointers */
    int spare_words[2];                      /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                        /* +0x24: banked turn credit */
    unsigned char variant;                   /* +0x26: variant template index */
    unsigned char kind_index;                /* +0x27: creature-kind index */
    unsigned char level;                     /* +0x28 */
    unsigned char armour;                    /* +0x29 */
    unsigned char shield;                    /* +0x2a: the collision damage scales with it */
    unsigned char row;                       /* +0x2b: the square it stands on */
    unsigned char column;                    /* +0x2c */
    unsigned char state_flags;               /* +0x2d: bit 4 = mid-spellcast */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct collision_shared_state {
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
    struct collision_actor far *hero;   /* +0x143: the hero */
};

#define collision_shared \
    (*(struct collision_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern int play_sound_effect();
extern int visit_owner_actions();
extern int write_message_line();
extern int select_record_mode();
extern void far * find_record_by_key_8();
extern int random_below();
extern void far * destroy_actor();
extern int draw_hit_points();

static char monster_hits_player[] = "a monster flys into you";
static char spellcast_interrupted[] = "the spellcast is interrupted";
static char player_hits_monster[] = "you fly into a monster";

/* One creature in flight strikes another: both run their collision action
   lists (kinds 0x405 and 0x402), an interrupted spellcast drops back to
   mode 1, and -- when the link gate below allows and the flier still has
   its kind-0x0b flight effect -- each may lose hit points rolled from the
   other's shield byte (heavier things hit harder).  The hero's hits line
   is redrawn afterwards. */
int resolve_actor_collision(struct collision_actor far *flying,
                            struct collision_actor far *struck)
{
    play_sound_effect(2);
    visit_owner_actions(struck, 0x405);
    visit_owner_actions(flying, 0x402);

    if (collision_shared.hero == struck) {
        write_message_line(monster_hits_player);
        if ((struck->state_flags & 4) != 0) {
            /* state bit 4: mid-spellcast; back to mode 1 (see select_record_mode) */
            select_record_mode(struck, 1);
            write_message_line(spellcast_interrupted);
        }
    }
    if (collision_shared.hero == flying)
        write_message_line(player_hits_monster);

    if ((flying->link == 0 || struck->link == 0) &&
        (flying->link != 0 || struck->link != 0 ||
         collision_shared.hero == struck ||
         collision_shared.hero == flying) &&
        (flying->link == 0 || collision_shared.hero != struck)) {
        /* kind 0x0b: the in-flight effect */
        if (find_record_by_key_8(flying->effects, 0x0b) != 0) {
            if (random_below(50) < 35) {
                struck->stats->hit_points -=
                    random_below((flying->shield / 50) << 3);
                if (struck->stats->hit_points < 0)
                    destroy_actor(struck);
            }
            if (random_below(50) < 19) {
                flying->stats->hit_points -=
                    random_below((struck->shield / 50) << 2);
                if (flying->stats->hit_points < 0)
                    destroy_actor(flying);
            }
        }
        if (collision_shared.hero == struck)
            draw_hit_points(struck);
        if (collision_shared.hero == flying)
            draw_hit_points(flying);
    }
    return 0;
}
