#include "gstate.h"
/* Item purification: linked poison/spoil effect removal recovered from MAJIK.EXE. */

/* Effect record head; the kind word is rewritten on the third stage. */
struct linked_record {
    struct linked_record far *next;     /* +0x00: pool-record chain */
    struct linked_record far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08: record kind */
};

/* The treated item record; its contents chain pointer at +0x14 is passed
   to the finders as its two halves. */
struct source_record {
    struct source_record far *next;     /* +0x00: pool-record chain */
    struct source_record far *previous; /* +0x04 */
    int kind;                           /* +0x08: record kind */
    int handler;                        /* +0x0a: handler-table index */
    int flags;                          /* +0x0c: word the event pump dispatches on */
    int tag;                            /* +0x0e: second identifier */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12 */
    int effects_offset;                 /* +0x14: low half of the effects chain pointer */
    int effects_segment;                /* +0x16: high half of the effects chain pointer */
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
extern void far *find_record_by_key_8();
extern int detach_and_free_object_run();
extern int finish_item_poisoning();
extern int write_message_line();

#ifndef QMAJIK_NATIVE_DATA_STAT
char first_linked_effect_message[] = "it is less poisoned";
char second_linked_effect_message[] = "it is less spoiled";
char linked_effects_complete_message[] = "item is now pure";
#endif

/* Purify the item: strip its poison (kind 0x801d) and spoil (0x3c)
   effects, then convert a 0x3d effect to the poisoned status kind 0x8032,
   run the poisoning finisher, and strip it with its 0x3e companion.
   Messages appear only while the hero is the acting record. */
int apply_actor_linked_effects(struct source_record far *source)
{
    struct linked_record far *record;

    record = find_record_by_key_8(source->effects_offset,
                                  source->effects_segment, 0x801d);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_actor_state.focus_actor == shared_actor_state.hero)
            write_message_line(first_linked_effect_message);
    }

    record = find_record_by_key_8(source->effects_offset,
                                  source->effects_segment, 0x3c);
    if (record != 0) {
        detach_and_free_object_run(source, record);
        if (shared_actor_state.focus_actor == shared_actor_state.hero)
            write_message_line(second_linked_effect_message);
    }

    record = find_record_by_key_8(source->effects_offset,
                                  source->effects_segment, 0x3d);
    if (record != 0) {
        record->kind = 0x8032;
        finish_item_poisoning(source, record);
        detach_and_free_object_run(source, record);
        record = find_record_by_key_8(source->effects_offset,
                                      source->effects_segment, 0x3e);
        detach_and_free_object_run(source, record);
    }

    if (shared_actor_state.focus_actor == shared_actor_state.hero)
        write_message_line(linked_effects_complete_message);
    return 1;
}
