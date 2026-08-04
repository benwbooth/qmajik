#include "gstate.h"
/* Sensitivity-effect creation recovered from MAJIK.EXE. */

/* The applying item effect; its kind indexes the master variant table
   (top bit 0x8000 marks the indexed form) and its magnitude carries the
   sensitivity strength. */
struct source_item {
    struct source_item far *next;     /* +0x00: pool-record chain */
    struct source_item far *previous; /* +0x04 */
    unsigned int kind;                /* +0x08: record kind / master-variant index */
    int handler;                      /* +0x0a: handler-table index */
    int flags;                        /* +0x0c: word the event pump dispatches on */
    int tag;                          /* +0x0e: second identifier */
    int strength;                     /* +0x10 */
    int amount;                       /* +0x12: magnitude - the sensitivity strength */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.  Only the
 * hero pointer is read here.
 */
struct current_actor_record {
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
    void far *hero;                     /* +0x143: the hero (player) pointer */
};

#define current_actor_record \
    (*(struct current_actor_record far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char master_variant_table[];
extern void far *prepend_effect_record();
extern int create_event_record();
extern int sprintf();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
static char message_buffer[1092] = {0};
static char sensitive_format[] = "you are sensitive to %s";
#endif

/* Attach the master variant's effect kind (entry word +0x15) to the
   actor on the arrival tag 0x3f0, expiring after thirty turns (event
   kind 0x8e), and tell the hero using the variant's text at +0x1b. */
int create_sensitivity(void far *actor, struct source_item far *item)
{
    void far *effect;
    unsigned int type = item->kind & 0x7fff;

    effect = prepend_effect_record(
        actor,
        *(int far *)(master_variant_table + type * 33 + 0x15),
        0, item->amount, 0x3f0, 0x73);
    create_event_record(0, actor, 0, 0, effect, 0x1e, 0x8e, 0);
    if (current_actor_record.hero == actor) {
        sprintf(
            message_buffer, sensitive_format,
            *(char far * far *)(master_variant_table + type * 33 + 0x1b));
        write_message_line(message_buffer);
    }
    return 1;
}
