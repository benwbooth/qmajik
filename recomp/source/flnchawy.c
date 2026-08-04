#include "gstate.h"
/* Actor splash reaction recovered from MAJIK.EXE. */

/* Record head of the splashed actor; only its effect chain is read. */
struct actor_record {
    struct actor_record far *next;     /* +0x00: pool-record chain */
    struct actor_record far *previous; /* +0x04 */
    void far *effects;                 /* +0x08: the creature's effect chain */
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
extern int play_sound_effect();
extern int write_message_line();
extern int strcpy();
extern int strcat();
extern char far *describe_related_owner();
extern void far *find_record_by_key_8();
extern void apply_escalating_wound();

#ifndef QMAJIK_NATIVE_DATA_STAT
char flinch_message_buffer[157];
char flinch_message_prefix[] = "the ";
char flinch_message_self[] = "you are splashed!";
char flinch_message_suffix[] = " is splashed";
char flinch_message_blocked[] =
    "fortunately you can breathe water!";
#endif

/* Report the splash (sound 11 for the hero), then wound the actor with
   the source unless a kind-0x5d effect (water breathing) protects it. */
int process_flinch(struct actor_record far *actor, void far *source)
{
    if (shared_actor_state.hero == actor) {
        play_sound_effect(11);
        write_message_line(flinch_message_self);
    } else {
        strcpy(flinch_message_buffer, flinch_message_prefix);
        strcat(flinch_message_buffer, describe_related_owner(actor));
        strcat(flinch_message_buffer, flinch_message_suffix);
        write_message_line(flinch_message_buffer);
    }

    if (find_record_by_key_8(actor->effects, 0x5d) != 0) {
        if (shared_actor_state.hero == actor)
            write_message_line(flinch_message_blocked);
    } else {
        apply_escalating_wound(actor, source);
    }
    return 0;
}
