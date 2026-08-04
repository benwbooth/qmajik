#include "gstate.h"
/* Paired scaled light-drop wrappers recovered from MAJIK.EXE. */

/* Effect record whose magnitude carries the light amount. */
struct amount_record {
    struct amount_record far *next;     /* +0x00: pool-record chain */
    struct amount_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int amount;                         /* +0x12: magnitude - the light amount */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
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
    void far *hero;                     /* +0x143: the hero (player) pointer */
};

#define shared_actor_state \
    (*(struct shared_actor_state_record far *)QMAJIK_GAME_DATA_BASE)
extern void far *create_generated_actor(int group, int type,
                                          int first, int value,
                                          int second, int third);
extern int place_map_object();
extern int apply_light();

/* Drop a factory-made light-bearing object (class 9, kind 2) on the
   square and run the light applier over it; when the acting record is
   not the hero the amount is applied tenfold (scaled up, then back
   down).  The original carries two byte-identical copies of this
   routine. */
int apply_scaled_effect_one(struct amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = create_generated_actor(9, 2, 0, 1, -1, -1);
    place_map_object(row, column, record);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->amount *= 10;
    apply_light(record, source);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->amount /= 10;
    return 1;
}

/* Byte-identical twin of apply_scaled_effect_one. */
int apply_scaled_effect_two(struct amount_record far *source,
                            int row, int column)
{
    void far *record;

    record = create_generated_actor(9, 2, 0, 1, -1, -1);
    place_map_object(row, column, record);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->amount *= 10;
    apply_light(record, source);
    if (shared_actor_state.focus_actor !=
        shared_actor_state.hero)
        source->amount /= 10;
    return 1;
}
