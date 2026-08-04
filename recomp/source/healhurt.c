#include "gstate.h"
/* Actor healing or pain effect recovered from MAJIK.EXE. */

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4). */
struct status_record {
    unsigned char stat_copy[6];        /* +0x00: working copies of the six base stats */
    unsigned char stats_base[6];       /* +0x06: the six base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: current hit points */
};

/* Partial view of a creature record (catalog section 3). */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    struct status_record far *status;  /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;             /* +0x18: role unrecorded */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;             /* +0x20: role unrecorded */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char actor_kind;          /* +0x27: creature-kind index */
};

/* Effect record whose magnitude carries the healing strength. */
struct effect_record {
    struct effect_record far *next;     /* +0x00: pool-record chain */
    struct effect_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the healing strength */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct shared_actor_state_record {
    unsigned char dgroup_head[10];      /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;   /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                     /* +0x0c: map-view squares across */
    int view_height;                    /* +0x0e: map-view squares down */
    int column_steps[10];               /* +0x10: per-direction column deltas */
    int row_steps[10];                  /* +0x24: per-direction row deltas */
    int direction_pairs[20];            /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                 /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];            /* +0x62: role unrecorded */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];          /* +0x6e: far pointers into the state string block */
    int spare_text_word;                /* +0xfe: role unrecorded */
    void far *run_image;                /* +0x100: run image / wipe tile */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;            /* +0x10c: role unrecorded */
    void far *wipe_image;               /* +0x110: saved square image the view is repaired with */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    char spare_clock_bytes[6];          /* +0x118: role unrecorded */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    char spare_level_bytes[7];          /* +0x122: role unrecorded */
    int shown_top;                      /* +0x129: last-drawn view corner */
    int shown_left;                     /* +0x12b */
    char spare_shown_bytes[4];          /* +0x12d: role unrecorded */
    void far *event_queue;              /* +0x131: event/holder list head */
    void far *focus_actor;              /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct actor_record far *hero;      /* +0x143: the hero (player) pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line();
extern int add_random_rolls(int count, int sides, int bonus);
extern void far *destroy_actor();
extern int draw_hit_points(struct actor_record far *actor);

#ifndef QMAJIK_NATIVE_DATA_STAT
static char pain_message[] = "the monster cringes in pain!";
static char player_better_message[] = "you feel better";
static char monster_better_message[] = "it feels better";
#endif

/* Healing harms creature kinds 3, 5, 6, and 9 (a d(amount/6+1)+6 roll of
   damage, dying below zero); everyone else regains max*amount/30 hit
   points, capped at maximum, and the hero's panel line is redrawn. */
int apply_healing_or_pain(struct actor_record far *actor,
                          struct effect_record far *effect)
{
    if (actor->actor_kind == 3 || actor->actor_kind == 5 ||
        actor->actor_kind == 6 || actor->actor_kind == 9) {
        write_message_line(pain_message);
        actor->status->hit_points -=
            add_random_rolls(1, effect->amount / 6 + 1, 6);
        if (actor->status->hit_points < 0)
            destroy_actor(actor);
    } else {
        actor->status->hit_points +=
            actor->status->maximum_hit_points * effect->amount / 30;
        actor->status->hit_points =
            actor->status->hit_points > actor->status->maximum_hit_points
                ? actor->status->maximum_hit_points
                : actor->status->hit_points;
        if (shared_actor_state.hero == actor) {
            write_message_line(player_better_message);
            draw_hit_points(actor);
        } else {
            write_message_line(monster_better_message);
        }
    }
    return 1;
}
