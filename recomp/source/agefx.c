#include "gstate.h"
/* Gripping damage and shield-scaled throw effect recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block; only the current hit
 * points at +0x10 are touched here.
 */
struct age_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
struct age_actor {
    struct age_actor far *next;         /* +0x00 */
    struct age_actor far *previous;     /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct age_stats far *stats;        /* +0x14: the stats block above */
    void far *inventory;                /* +0x18: pack chain */
    void far *equipment_slots;          /* +0x1c: sixteen slot pointers */
    int spare_words[2];                 /* +0x20: cleared on reuse; no reader found */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a: the throw bands below shrink as it rises */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: bit 4 = mid-spellcast */
};

/* Partial pool-record view of the grip effect; +0x12 is its force. */
struct age_source {
    struct age_source far *next;        /* +0x00 */
    struct age_source far *previous;    /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: the grip's force */
};

/* Partial pool-record view of the flight effect raised below. */
struct age_effect {
    struct age_effect far *next;        /* +0x00 */
    struct age_effect far *previous;    /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    unsigned int flags;                 /* +0x0c: bit 1 set as it is attached */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct age_shared_state {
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
    struct age_actor far *hero;         /* +0x143: the hero */
};

#define age_shared \
    (*(struct age_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table_end;
/* Where the current area effect was centred (master_variant_table_end+2368/2370,
   flat 0x4E431/0x4E433); victims are flung directly away from it. */
#define blast_origin_row \
    (*(int far *)(&master_variant_table_end + 2368U))
#define blast_origin_column \
    (*(int far *)(&master_variant_table_end + 2370U))
extern int write_message_line();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern int age_resistance(struct age_actor far *actor, int kind);
#endif
extern int set_record_state();
extern void far * destroy_actor();
extern void far * prepend_effect_record();
extern int direction_from_delta();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void choose_age_displacement(unsigned int row, unsigned int column,
                                    unsigned int far *new_row,
                                    unsigned int far *new_column,
                                    int distance, int direction);
#endif
extern void far * make_record();
extern int insert_node_after();
extern int move_actor_along_line();

static char focus_age_damage_message[] = "you are seized tightly!";
#define initialized_age_actor_message focus_age_damage_message
static char displaced_age_actor_message[] =
    "an unseen hand throws you across the room!";
static char stationary_age_actor_message[] =
    "an unseen hand shakes you around";

/* An unseen grip seizes the victim: its force, less the victim's kind-0x1d
   effect total (tripled for anything that is not the hero, capped at 90%),
   comes off the hit points and interrupts a spellcast.  A survivor may then
   be thrown away from the blast origin: the throw distance falls off in
   bands of the shield byte, and travel runs as a kind-0x0b flight effect
   with a kind-0x3f destination child.  The position is captured before
   move_actor_along_line runs, so the "thrown across the room" line can
   never be chosen (as recovered).  Answers 1 only when the victim dies. */
int apply_age_displacement(struct age_actor far *actor,
                           struct age_source far *source)
{
    unsigned int far *row_address;
    unsigned int far *column_address;
    unsigned int destination_row;
    unsigned int destination_column;
    int quarter_force;
    struct age_effect far *effect;
    void far *destination;
    int direction;
    int resistance;
    register int displacement;
    register int damage;

    if (age_shared.hero == actor)
        write_message_line(focus_age_damage_message);

    damage = source->magnitude;
    /* kind 0x1d: the effect total mitigating grips and blasts */
    resistance = age_resistance(actor, 0x1d);
    if (age_shared.hero != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage;
    actor->stats->hit_points -= damage;
    if ((actor->state_flags & 4) != 0) {
        /* state bit 4: mid-spellcast; back to mode 1 (see set_record_state) */
        set_record_state(actor, 1);
        write_message_line(spellcast_interrupted);
    }
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }

    quarter_force = source->magnitude / 4;
    if (actor->shield < 20)
        displacement = quarter_force * 20 + 20;
    else if (actor->shield < 50)
        displacement = quarter_force * 20;
    else if (actor->shield < 100)
        displacement = quarter_force * 20 - 20;
    else if (actor->shield < 175)
        displacement = quarter_force * 20 - 40;
    else if (actor->shield < 250)
        displacement = quarter_force * 20 - 60;
    else
        displacement = 0;

    if (displacement > 0) {
        /* kind 0x0b: the in-flight effect; its magnitude is the momentum */
        effect = prepend_effect_record(actor, 0x0b, 0, displacement, 0, 0);
        effect->flags |= 1;
        row_address = &destination_row;
        column_address = &destination_column;
        direction = direction_from_delta(actor->row - blast_origin_row,
                                  actor->column - blast_origin_column);
        choose_age_displacement(actor->row, actor->column,
                                row_address, column_address,
                                displacement / 10, direction);
        /* kind 0x3f: flight destination, row<<8|column packed in the magnitude */
        destination = make_record(
            0x3f, 0, (destination_row << 8) | destination_column, 0, 0);
        insert_node_after(effect, destination);
        destination_row = actor->row;
        destination_column = actor->column;
        if (age_shared.hero == actor) {
            if (actor->row != destination_row && actor->column != destination_column)
                write_message_line(displaced_age_actor_message);
            else
                write_message_line(stationary_age_actor_message);
        }
        move_actor_along_line(actor, effect);
    }
    return 0;
}
