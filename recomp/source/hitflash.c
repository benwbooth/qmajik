#include "gstate.h"
/* Impact damage with a glyph flash on the struck square recovered from MAJIK.EXE. */

/*
 * Partial item-family view of the struck thing: quality at +0x0a, the
 * square it lies on at +0x0d/+0x0e, flags word at +0x10 (0x80 = freed).
 */
struct impact_source {
    struct impact_source far *next;     /* +0x00 */
    struct impact_source far *previous; /* +0x04 */
    int level;                          /* +0x08 */
    unsigned char quality;              /* +0x0a: absorbs the hits as durability */
    unsigned char appearance;           /* +0x0b */
    unsigned char grade;                /* +0x0c */
    unsigned char row;                  /* +0x0d: the square it lies on */
    unsigned char column;               /* +0x0e */
    unsigned char variant;              /* +0x0f */
    int flags;                          /* +0x10: 0x80 = freed record */
};

/* Partial pool-record view of the striking effect; +0x12 is its force. */
struct impact_effect {
    struct impact_effect far *next;     /* +0x00 */
    struct impact_effect far *previous; /* +0x04 */
    unsigned int kind;                  /* +0x08 */
    unsigned int handler;               /* +0x0a */
    int flags;                          /* +0x0c: 0x80 = freed record */
    unsigned int tag;                   /* +0x0e */
    int strength;                       /* +0x10 */
    int magnitude;                      /* +0x12: the impact's force */
};

/*
 * View of the game-state block at DS 4057 (flat 0x40570); offsets follow
 * recomp/NAMING-catalog.md section 11.  The draw-through glyph byte, the
 * wipe image, the view corner and the hero pointer are read here.
 */
struct impact_shared_state {
    unsigned char dgroup_prefix[10];    /* DGROUP starts ten bytes before its first C object */
    unsigned int chosen_glyph;          /* +0x0a: chosen rubble-glyph word */
    int view_width;                     /* +0x0c */
    int view_height;                    /* +0x0e */
    int column_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];               /* +0x10: per-direction column deltas (0x40580) */
    int row_steps[QMAJIK_DIRECTION_TABLE_ENTRIES];                  /* +0x24: per-direction row deltas (0x40594) */
    unsigned char direction_table_tail[QMAJIK_DIRECTION_PAIR_BYTES]; /* +0x38: remaining direction/path tables */
    unsigned char output_glyph;         /* +0x60: one-character string glyphs are drawn through */
    unsigned char glyph_help_prefix[11];   /* +0x61: glyph terminator and help-table prefix */
    int map_showing;                    /* +0x6c: zero until the dungeon view is on screen */
    unsigned char help_and_message_storage[QMAJIK_HELP_MESSAGE_STORAGE_BYTES]; /* +0x6e: help pointers and message/glyph strings */
    void far *run_image;                /* +0x100 */
    void far *region_buffer;            /* +0x104 */
    void far *grid;                     /* +0x108: the 100x50 grid of 8-byte squares */
    void far *reserved_runtime_pointer;       /* +0x10c: mapped pointer slot; no reader recovered */
    void far *wipe_image;               /* +0x110: saved square image the flash stamps */
    int view_top;                       /* +0x114: map corner the view shows */
    int view_left;                      /* +0x116 */
    unsigned char view_transition_state[QMAJIK_VIEW_TRANSITION_STATE_BYTES]; /* +0x118: view transition words through scroll margin */
    int game_clock;                     /* +0x11e: the turn counter */
    int dungeon_level;                  /* +0x120 */
    unsigned char event_allocator_state[QMAJIK_EVENT_ALLOCATOR_STATE_BYTES]; /* +0x122: event free-list head and allocator state */
    int shown_top;                      /* +0x129: last-drawn corner */
    int shown_left;                     /* +0x12b */
    unsigned char event_queue_prefix[QMAJIK_EVENT_QUEUE_STATE_BYTES];   /* +0x12d: state immediately before the event-queue head */
    void far *holders;                  /* +0x131: event queue / holder list head */
    void far *acting_creature;          /* +0x135: the creature whose turn is running */
    int message_line;                   /* +0x139: which message line is next */
    void far *screen;                   /* +0x13b: glyph+flag cell grid, 50 per row */
    void far *live_creatures;            /* +0x13f: head of the live-creature chain */
    void far *hero;                     /* +0x143: the hero */
};

extern int random_below();
extern int position_is_in_view();
extern int play_sound_effect();
extern int can_see_coordinate();
extern int putimage();
extern int moveto();
extern int map_cell_glyph();
extern int draw_game_text();
#ifndef QMAJIK_COMBAT_TRANSLATION_UNIT
extern void destroy_impacted_source(struct impact_source far *source,
                                    struct impact_effect far *effect);
#endif

#define impact_shared \
    (*(struct impact_shared_state far *)QMAJIK_GAME_DATA_BASE)
extern unsigned char video_class;
/* video_class is the video-class byte at flat 0x522B1; the words 26 and
   50 bytes past it are the square's pixel steps across (0x522CB) and down
   (0x522E3) -- catalog section 12. */
#define impact_step_across \
    (*(unsigned int far *)(&video_class + 26U))
#define impact_step_down \
    (*(unsigned int far *)(&video_class + 50U))

static char restored_character[] = "~";

/* An impact reaches a lying thing: a third of the force plus one may come
   off its quality, and when the square is on view with the hero holding
   line of sight, the square's glyph is flashed (wipe image, true glyph,
   spin, wipe image, tilde).  At quality zero the thing is destroyed
   (record destruction in this unit); quality's unsigned byte wraps past
   zero rather than going negative (as recovered).  Answers 0 only while
   the thing still stands. */
int apply_visible_impact(struct impact_source far *source,
                         struct impact_effect far *effect)
{
    register int delay;
    int damage;
    int character;

    if (source->flags != QMAJIK_RECORD_FREED && effect->flags != QMAJIK_RECORD_FREED) {
        damage = effect->magnitude / 3 + 1;
        if (random_below(10) < 4 &&
            position_is_in_view(source->row, source->column) != 0) {
            play_sound_effect(QMAJIK_SOUND_HISS_CONTINUOUS);
            if (can_see_coordinate(impact_shared.hero,
                                        source->row, source->column) != 0) {
                /* rows step across the screen, columns step down */
                putimage(
                    (source->row - impact_shared.view_top + 1) *
                        impact_step_across,
                    (source->column - impact_shared.view_left + 1) *
                        impact_step_down,
                    impact_shared.wipe_image, 0);
                moveto(
                    (source->row - impact_shared.view_top + 1) *
                        impact_step_across,
                    (source->column - impact_shared.view_left + 1) *
                        impact_step_down);
                character = map_cell_glyph(source->row,
                                                  source->column);
                impact_shared.output_glyph = (unsigned char)character;
                draw_game_text(
                    0, &impact_shared.output_glyph);
                /* raw spin: the flash's duration */
                for (delay = 0; delay <= 5000; delay++)
                    ;
                putimage(
                    (source->row - impact_shared.view_top + 1) *
                        impact_step_across,
                    (source->column - impact_shared.view_left + 1) *
                        impact_step_down,
                    impact_shared.wipe_image, 0);
                moveto(
                    (source->row - impact_shared.view_top + 1) *
                        impact_step_across,
                    (source->column - impact_shared.view_left + 1) *
                        impact_step_down);
                draw_game_text(0, restored_character);
                for (delay = 0; delay <= 10000; delay++)
                    ;
            }
        }
        if (random_below(10) < 4)
            source->quality -= (unsigned char)damage;
        if (source->quality > 0)
            goto still_active;
        destroy_impacted_source(source, effect);
    }
    return 1;

still_active:
    return 0;
}
