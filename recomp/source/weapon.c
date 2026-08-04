#include "gstate.h"
/* Acid-exposure tick with pack corrosion recovered from MAJIK.EXE. */

/*
 * Partial view of the 28-byte creature stats block; only the current hit
 * points at +0x10 are touched here.
 */
struct weapon_stats {
    unsigned char stat_copy[6];         /* +0x00: working copies of the six stats */
    unsigned char stat_base[6];         /* +0x06: the six base stats */
    unsigned char to_hit;               /* +0x0c: seventh stat, to-hit in combat */
    unsigned char damage;               /* +0x0d: eighth stat, damage in combat */
    int maximum_hit_points;             /* +0x0e */
    int hit_points;                     /* +0x10: current hit points */
};

/*
 * Partial item-family view of one pack item: its quality byte at +0x0a
 * corrodes away here.
 */
struct weapon_item {
    struct weapon_item far *next;       /* +0x00: rest of the pack chain */
    struct weapon_item far *previous;   /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a: the corroding durability */
};

/* Partial creature-record view (49 bytes; recomp/NAMING.md). */
struct weapon_actor {
    struct weapon_actor far *next;      /* +0x00 */
    struct weapon_actor far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's own effect chain */
    unsigned int flags;                 /* +0x0c: header flags word */
    unsigned int tag;                   /* +0x0e: second identifier */
    void far *quarry;                   /* +0x10: what it has fixed on */
    struct weapon_stats far *stats;     /* +0x14: the stats block above */
    struct weapon_item far *inventory;  /* +0x18: pack chain, corroded below */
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

/* Partial pool-record view of the acid effect itself. */
struct weapon_effect {
    struct weapon_effect far *next;     /* +0x00 */
    struct weapon_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a: handler-table index */
    unsigned int flags;                 /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: how strong the acid is */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  Only the hero pointer at +0x143
 * is read here.
 */
struct weapon_shared_state {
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
    struct weapon_actor far *hero;      /* +0x143: the hero */
};

#define weapon_shared \
    (*(struct weapon_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern char far shared_message_buffer[];
#define weapon_message_buffer shared_message_buffer
extern int random_below();
extern int play_sound_effect();
extern int write_message_line();
extern int strcpy();
extern int strcat();
extern char far * format_item_display_name();
extern int unlink_inventory_node();
extern long find_visible_actor();
extern char far * describe_related_owner();
extern int count_effect_amount();
extern void far * destroy_actor();

static char focus_hit_message[] = "the acid burns you";
static char focus_glance_message[] = "you are surrounded by acid";
static char item_damage_prefix[] = "the";
static char item_damage_suffix[] = " in your pack corrodes!";
static char broken_item_reason[] = "crumbled";
#ifndef remote_hit_prefix
static char remote_hit_prefix[] = "the ";
#endif
static char remote_hit_suffix[] = " is burned by acid";

/* One tick in acid: half the effect's magnitude, less the victim's
   kind-0x44 acid-resistance total (tripled for anything that is not the
   hero, capped at 90%), comes off the hit points.  A splashed hero may
   also have pack items corrode -- each loses a point of quality, crumbling
   away at zero -- while a monster the hero can see is named "burned by
   acid".  Answers 1 when the bearer was already gone, the effect freed,
   or the victim dies of it. */
int resolve_weapon_impact(struct weapon_actor far *actor,
                          struct weapon_effect far *effect)
{
    struct weapon_item far *item;
    register int damage;
    register int resistance;

    if ((actor->state_flags & 0x80) != 0)
        return 1;
    if (effect->flags == 0x80)
        return 1;
    if (random_below(4) - 1 == 0)
        return 0;

    damage = effect->magnitude;
    if (weapon_shared.hero == actor) {
        play_sound_effect(0x13);
        if (random_below(10) < 6)
            write_message_line(focus_hit_message);
        else
            write_message_line(focus_glance_message);

        if (random_below(100) < effect->magnitude) {
            item = actor->inventory;
            while (item != 0) {
                if (random_below(100) < 34) {
                    item->quality = item->quality - 1;
                    strcpy(weapon_message_buffer,
                                     item_damage_prefix);
                    strcat(weapon_message_buffer,
                                       format_item_display_name(item));
                    strcat(weapon_message_buffer,
                                       item_damage_suffix);
                    write_message_line(weapon_message_buffer);
                    if (item->quality <= 0) {
                        unlink_inventory_node(actor, item,
                                                  broken_item_reason);
                        break;
                    }
                }
                item = item->next;
            }
        }
    }
    else if (random_below(10) < 6) {
        if (find_visible_actor(weapon_shared.hero->row,
                               weapon_shared.hero->column,
                               actor->row, actor->column) != 0) {
            strcpy(weapon_message_buffer, remote_hit_prefix);
            strcat(weapon_message_buffer,
                               describe_related_owner(actor));
            strcat(weapon_message_buffer,
                               remote_hit_suffix);
            write_message_line(weapon_message_buffer);
        }
    }

    /* kind 0x44: the acid-resistance effect total */
    resistance = count_effect_amount(actor, 0x44);
    if (weapon_shared.hero != actor)
        resistance *= 3;
    resistance = resistance > 90 ? 90 : resistance;
    damage -= damage * resistance / 100;
    damage = damage < 0 ? 0 : damage / 2;
    actor->stats->hit_points -= damage;
    if (actor->stats->hit_points < 0) {
        destroy_actor(actor);
        return 1;
    }
    return 0;
}
