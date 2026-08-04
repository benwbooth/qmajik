#include "gstate.h"
/* Three-stage actor stat restoration recovered from MAJIK.EXE. */

/* Partial view of the 28-byte stats block at creature+0x14 (catalog
   section 4).  The working copies at +0x00 hold the undrained values the
   base stats are restored toward; the pace byte is restored down toward
   the working pace. */
struct actor_resources {
    unsigned char strength_copy;       /* +0x00: working copy of the first base stat */
    unsigned char agility_copy;        /* +0x01: working copy of the second base stat */
    unsigned char other_copies[4];     /* +0x02: working copies of the other base stats */
    unsigned char base_strength;       /* +0x06: first base stat ("you are stronger") */
    unsigned char base_agility;        /* +0x07: second base stat ("you are nimbler") */
    unsigned char stats_base_rest[4];  /* +0x08: the remaining base stats */
    unsigned char to_hit;              /* +0x0c: seventh stat (to-hit in combat) */
    unsigned char damage;              /* +0x0d: eighth stat (damage in combat) */
    int maximum_hit_points;            /* +0x0e */
    int hit_points;                    /* +0x10: current hit points */
    unsigned char morale;              /* +0x12 */
    unsigned char mana;                /* +0x13 */
    long experience;                   /* +0x14 */
    unsigned char pace_now;            /* +0x18: working pace - the restore floor */
    unsigned char pace;                /* +0x19: pace trait; lowered for "you are faster" */
};

/* Partial view of a creature record (catalog section 3). */
struct actor_record {
    struct actor_record far *next;         /* +0x00: pool-record chain */
    struct actor_record far *previous;     /* +0x04 */
    void far *effects;                     /* +0x08: the creature's effect chain */
    void far *target;                      /* +0x0c: actor link (chase target) */
    void far *quarry;                      /* +0x10: what it has fixed on */
    struct actor_resources far *resources; /* +0x14: 28-byte stats/kind block */
};

/* Effect record whose magnitude carries the restoration strength. */
struct source_effect {
    struct source_effect far *next;     /* +0x00: pool-record chain */
    struct source_effect far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the restoration strength */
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
extern void far *find_record_by_key_8();
extern int remove_actor_effect_chain();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char restore_first_message[] = "you are faster";
char restore_second_message[] = "you are stronger";
char restore_third_message[] = "you are nimbler";
#endif

/* Spend amount/10 + 1 points of restoration: first strip any kind-0x86
   effect, then lower the pace byte toward the working pace (faster),
   raise base strength toward its working copy (stronger), and raise base
   agility toward its working copy (nimbler), telling the hero each step. */
int restore_actor_resources(struct actor_record far *actor,
                            struct source_effect far *source)
{
    void far *effect;
    register int remaining;

    if ((effect = find_record_by_key_8(actor->effects, 0x86)) != 0)
        remove_actor_effect_chain(actor, effect);

    remaining = source->amount / 10 + 1;
    while (remaining != 0 &&
           actor->resources->pace >
               actor->resources->pace_now) {
        actor->resources->pace--;
        remaining--;
        if (shared_actor_state.hero == actor)
            write_message_line(restore_first_message);
    }

    while (remaining != 0 &&
           actor->resources->base_strength <
               actor->resources->strength_copy) {
        actor->resources->base_strength++;
        remaining--;
        if (shared_actor_state.hero == actor)
            write_message_line(restore_second_message);
    }

    while (remaining != 0 &&
           actor->resources->base_agility <
               actor->resources->agility_copy) {
        actor->resources->base_agility++;
        remaining--;
        if (shared_actor_state.hero == actor)
            write_message_line(restore_third_message);
    }
    return 0;
}
