#include "gstate.h"
/* Smoke-exposure tick recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block; only the current hit
 * points at +0x10 are touched here.
 */
struct actor_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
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
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26 */
    unsigned char kind_index;           /* +0x27 */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: 0x80 = no longer there */
};

/* Partial pool-record view of the smoke effect itself. */
struct effect_record {
    struct effect_record far *next;     /* +0x00 */
    struct effect_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: how thick the smoke is */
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
extern char far shared_message_buffer[];
#define message_buffer shared_message_buffer
extern int random_below();
extern int play_sound_effect();
extern int write_message_line();
extern long find_visible_actor();
extern int strcpy();
extern int strcat();
extern char far * describe_related_owner();
#ifdef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void far * destroy_actor();
#else
extern void far * destroy_actor();
#endif

static char player_smoke_message[] = "the smoke makes you cough";
static char actor_prefix[] = "the ";
static char actor_smoke_suffix[] = " is enveloped in smoke";

/* One tick inside smoke: usually a quarter of the effect's magnitude
   comes off the victim's hit points; the hero coughs aloud, and a monster
   the hero can see (find_visible_actor tests the line of sight) is named
   "enveloped in smoke".  Answers 1 when the bearer was already gone, the
   effect freed, or the victim dies of it. */
int update_actor_smoke_damage(struct actor_record far *actor,
                              struct effect_record far *effect)
{
    register int damage;

    if ((actor->state_flags & 0x80) != 0)
        return 1;
    if (effect->flags == 0x80)
        return 1;
    if (random_below(4) - 1 == 0)
        goto survived;

    damage = effect->magnitude;
    play_sound_effect(17);
    if (shared_actor_state.current_actor == actor) {
        if (random_below(10) < 6)
            write_message_line(player_smoke_message);
    } else if (random_below(10) < 6 &&
               find_visible_actor(shared_actor_state.current_actor->row,
                                   shared_actor_state.current_actor->column,
                                   actor->row, actor->column) != 0) {
        strcpy(message_buffer, actor_prefix);
        strcat(message_buffer, describe_related_owner(actor));
        strcat(message_buffer, actor_smoke_suffix);
        write_message_line(message_buffer);
    }

    damage = damage < 0 ? 0 : damage / 4;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points >= 0)
        goto survived;
    destroy_actor(actor);
    return 1;

survived:
    return 0;
}
