#include "gstate.h"
/* Actor fleeing gate recovered from MAJIK.EXE. */

/* Partial view of a creature record (catalog section 3); its kind index
   and level decide whether the scare takes. */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
    void far *target;                  /* +0x0c: actor link (chase target) */
    void far *quarry;                  /* +0x10: what it has fixed on */
    void far *stats;                   /* +0x14: 28-byte stats/kind block */
    void far *stats_spare;             /* +0x18: role unrecorded */
    void far *slots;                   /* +0x1c: sixteen equipment-slot pointers */
    void far *slots_spare;             /* +0x20: role unrecorded */
    int stored_moves;                  /* +0x24: banked turn credit */
    unsigned char variant;             /* +0x26: variant template index */
    unsigned char kind_index;          /* +0x27: creature-kind index */
    unsigned char level;               /* +0x28 */
};

/*
 * Partial view of the game-state block at the DGROUP base (flat 0x40570);
 * offsets and names follow recomp/NAMING-catalog.md section 11.
 */
struct action_state_record {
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
    struct actor_record far *focus;     /* +0x135: actor the running action applies to */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen_cells;             /* +0x13b: the drawn character grid */
    long creatures_alive;               /* +0x13f */
    struct actor_record far *hero;      /* +0x143: the hero (player) pointer */
};

#define action_state \
    (*(struct action_state_record far *)QMAJIK_GAME_DATA_BASE)
extern int write_message_line();
#ifndef QMAJIK_STATUS_TRANSLATION_UNIT
extern void start_actor_fleeing(struct actor_record far *actor,
                                void far *source);
#endif

#ifndef QMAJIK_NATIVE_DATA_STAT
static char no_effect_message[] = "it has no effect";
static char fleeing_message[] = "it turns and runs!";
#endif

/* Scare the actor into fleeing when it is one of the vulnerable creature
   kinds (3, 5, 6, 9) and its level does not exceed the acting record's;
   the message is only written while the hero is the one acting. */
int apply_fleeing_if_vulnerable(struct actor_record far *actor,
                                void far *source)
{
    if ((actor->kind_index == 3 || actor->kind_index == 5 ||
         actor->kind_index == 6 ||
         actor->kind_index == 9) &&
        actor->level <= action_state.focus->level)
        goto actor_flees;

    if (action_state.focus == action_state.hero)
        write_message_line(no_effect_message);
    goto finished;

actor_flees:
    if (action_state.focus == action_state.hero)
        write_message_line(fleeing_message);
    start_actor_fleeing(actor, source);

finished:
    return 0;
}
