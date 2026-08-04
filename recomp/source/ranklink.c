#include "gstate.h"
/* Temperament-gated creature detection and quarry linking recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); its temperament
   decides whether the detection takes, and a detected creature is stored
   as the focus actor's quarry. */
struct actor_record {
    struct actor_record far *next;      /* +0x00: pool-record chain */
    struct actor_record far *previous;  /* +0x04 */
    void far *effects;                  /* +0x08: the creature's effect chain */
    void far *target;                   /* +0x0c: actor link (chase target) */
    struct actor_record far *quarry;    /* +0x10: what it has fixed on */
    void far *stats;                    /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;              /* +0x18: role unrecorded */
    void far *slots;                    /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;              /* +0x20: role unrecorded */
    int stored_moves;                   /* +0x24: banked turn credit */
    unsigned char variant;              /* +0x26: variant template index */
    unsigned char kind_index;           /* +0x27: creature-kind index */
    unsigned char level;                /* +0x28 */
    unsigned char armour;               /* +0x29 */
    unsigned char shield;               /* +0x2a */
    unsigned char row;                  /* +0x2b: the square it stands on */
    unsigned char column;               /* +0x2c */
    unsigned char state_flags;          /* +0x2d: hunting/asleep/confused/... bits */
    unsigned char glyph;                /* +0x2e: display code */
    unsigned char temperament;          /* +0x2f: chase-ladder rank (0 timid ... 6 wary) */
};

/* The detecting effect record; its kind indexes the master variant table. */
struct source_effect {
    struct source_effect far *next;     /* +0x00: pool-record chain */
    struct source_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: record kind / master-variant index */
};

/* One 33-byte master variant entry (table at 0x4ca50, catalog section 7);
   only the text slot at +0x1b is read here. */
struct effect_variant {
    char variant_head[4];              /* +0x00: role unrecorded */
    int glyph;                         /* +0x04: the variant's glyph word */
    char glyph_tail[3];                /* +0x06: role unrecorded */
    int expiry_flags;                  /* +0x09 */
    int strength;                      /* +0x0b */
    int variant_handler;               /* +0x0d */
    int on_lying_kind;                 /* +0x0f: effect run while lying on the ground */
    int on_creature_kind;              /* +0x11: effect run while on a creature */
    int always_kind;                   /* +0x13: effect run either way */
    int effect_kind;                   /* +0x15: the effect kind this variant applies */
    int expiry_clear_mask;             /* +0x17 */
    int duration;                      /* +0x19: base duration of the effect */
    char far *name;                    /* +0x1b: the variant's status text */
    int variant_tail;                  /* +0x1f: role unrecorded */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct shared_actor_state_record {
    unsigned char dgroup_head[10];       /* bytes ahead of the first C data object (gstate.h) */
    unsigned int chosen_rubble_glyph;    /* +0x0a: the chosen rubble glyph as a word */
    int view_width;                      /* +0x0c: map-view squares across */
    int view_height;                     /* +0x0e: map-view squares down */
    int column_steps[10];                /* +0x10: per-direction column deltas */
    int row_steps[10];                   /* +0x24: per-direction row deltas */
    int direction_pairs[20];             /* +0x38: direction-walk word pairs (see gridcalc.c) */
    char glyph_echo[2];                  /* +0x60: one-character string glyphs are drawn through */
    int spare_view_words[5];             /* +0x62: role unrecorded */
    int map_showing;                     /* +0x6c: zero until the dungeon view is on screen */
    char far *state_texts[36];           /* +0x6e: far pointers into the state string block */
    int spare_text_word;                 /* +0xfe: role unrecorded */
    void far *run_image;                 /* +0x100: run image / wipe tile */
    void far *region_buffer;             /* +0x104 */
    void far *grid;                      /* +0x108: the 100x50 grid of 8-byte entries */
    void far *spare_pointer;             /* +0x10c: role unrecorded */
    void far *wipe_image;                /* +0x110: saved square image the view is repaired with */
    int view_top;                        /* +0x114: map corner the view shows */
    int view_left;                       /* +0x116 */
    char spare_clock_bytes[6];           /* +0x118: role unrecorded */
    int game_clock;                      /* +0x11e: the turn counter */
    int dungeon_level;                   /* +0x120 */
    char spare_level_bytes[7];           /* +0x122: role unrecorded */
    int shown_top;                       /* +0x129: last-drawn view corner */
    int shown_left;                      /* +0x12b */
    char spare_shown_bytes[4];           /* +0x12d: role unrecorded */
    void far *event_queue;               /* +0x131: event/holder list head */
    struct actor_record far *focus_actor;/* +0x135: actor the running action applies to */
    int message_line;                    /* +0x139: which message line is next */
    void far *screen_cells;              /* +0x13b: the drawn character grid */
    long creatures_alive;                /* +0x13f */
    struct actor_record far *hero;       /* +0x143: the hero (player) pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table_end;
/* The 33-byte master variant table at 0x4ca50 (the anchor public sits
   4257 bytes past its base). */
#define effect_variants \
    ((struct effect_variant far *)(&master_variant_table_end - 4257U))
extern char far *describe_related_owner();
extern int sprintf();
extern int write_message_line();
extern int position_is_in_view(int row, int column);
extern int place_map_glyph(unsigned char glyph, int row, int column);

#ifndef QMAJIK_NATIVE_DATA_STAT
char rank_link_message[157];
char rank_link_format[] = "You detect the %s %s";
#endif

/* Detection sweep visitor: effect kind 0x803a takes wary-or-worse
   creatures (temperament >= 6), 0x803b timid ones (<= 3).  A detecting
   hero gets "You detect the <variant> <creature>" and a '+' blink on the
   square; a detecting monster fixes the creature as its quarry instead. */
int apply_rank_gated_focus_link(struct actor_record far *actor,
                                struct source_effect far *effect)
{
    register int variant;

    variant = effect->kind & 0x7fff;
    if (actor == 0)
        return 0;
    if (shared_actor_state.focus_actor == actor)
        return 0;

    if ((effect->kind == 0x803a && actor->temperament >= 6) ||
        (effect->kind == 0x803b && actor->temperament <= 3)) {
        if (shared_actor_state.focus_actor ==
            shared_actor_state.hero) {
            sprintf(rank_link_message, rank_link_format,
                                 effect_variants[variant].name,
                                 describe_related_owner(actor));
            write_message_line(rank_link_message);
            if (position_is_in_view(actor->row, actor->column) != 0)
                place_map_glyph(0x2b, actor->row, actor->column);
        } else if (shared_actor_state.focus_actor->quarry == 0) {
            shared_actor_state.focus_actor->quarry = actor;
        }
    }
    return 0;
}
