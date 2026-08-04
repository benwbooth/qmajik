#include "gstate.h"
/* Focused-actor lingering-status message recovered from MAJIK.EXE. */

/* Actor records are handled purely by address here. */
struct actor_record {
    char record_head;
};

/* Effect record head; the kind word's low fifteen bits index the master
   variant table (top bit 0x8000 marks the indexed form). */
struct effect_record {
    struct effect_record far *next;     /* +0x00: pool-record chain */
    struct effect_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: record kind */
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
extern unsigned char master_variant_table[];
extern int random_below();
extern int sprintf();
extern int write_message_line();
extern int update_actor_rest();

#ifndef QMAJIK_NATIVE_DATA_STAT
char message_buffer[536];
static char lingering_status_format[] = "you are still %s";
#endif

/* When the lingering effect belongs to the hero, say "you are still <x>"
   six times in ten, taking the status name from the 33-byte master
   variant table (+0x1b, the expiry text slot), then charge the rest. */
int report_lingering_status(struct actor_record far *actor,
                            struct effect_record far *effect)
{
    if (shared_actor_state.hero == actor) {
        if (random_below(10) < 6) {
            sprintf(
                message_buffer, lingering_status_format,
                *(char far * far *)(
                    master_variant_table + (effect->kind & 0x7fff) * 33 + 0x1b));
            write_message_line(message_buffer);
        }
    }
    update_actor_rest(actor);
    return 1;
}
